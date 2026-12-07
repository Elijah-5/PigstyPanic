#!/usr/bin/env python3
"""Export this project's public chat messages. Never exports reasoning or system/developer text."""
import argparse
import json
from pathlib import Path

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", required=True, type=Path)
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[1]
    messages = []
    calls = {}
    for line in args.source.open(encoding="utf-8"):
        try: entry = json.loads(line)
        except json.JSONDecodeError: continue
        if entry.get("type") != "response_item": continue
        item = entry.get("payload", {})
        kind = item.get("type")
        if kind == "message" and item.get("role") in ("user", "assistant"):
            if item.get("channel") not in (None, "commentary", "final"): continue
            text = "\n".join(c.get("text", "") for c in item.get("content", [])
                             if c.get("type") in ("input_text", "output_text", "text"))
            if not text.strip() or text.startswith("<environment_context>"): continue
            messages.append({"timestamp": entry.get("timestamp"), "role": item["role"],
                             "phase": item.get("channel"), "text": text})
        if kind in ("function_call", "custom_tool_call"):
            name = item.get("name", "")
            if name.endswith("request_user_input") or name.endswith("request_user_input_async"):
                calls[item.get("call_id")] = name
                messages.append({"timestamp": entry.get("timestamp"), "role": "clarification_question",
                                 "text": item.get("arguments", item.get("input", ""))})
        if kind in ("function_call_output", "custom_tool_call_output") and item.get("call_id") in calls:
            messages.append({"timestamp": entry.get("timestamp"), "role": "clarification_result",
                             "text": item.get("output", "")})
    destination = root / "Docs/AI"
    destination.mkdir(parents=True, exist_ok=True)
    result = {"thread_id": "01a24364-edbf-7c41-b4d9-f26504a28b22", "date": "2026-12-04",
              "timezone": "America/Chicago", "snapshot_in_progress": True,
              "export_policy": "Public user/assistant messages and clarification questions/results only. Internal reasoning, system/developer messages, command/tool outputs and embedded image bytes are excluded.",
              "messages": messages}
    (destination / "chat_transcript.json").write_text(json.dumps(result, ensure_ascii=False, indent=2), encoding="utf-8")
    markdown = ["# Pigsty Panic — public development chat", "", result["export_policy"],
                "", "Snapshot taken during implementation; image prompts are also stored beside the corresponding assets.", ""]
    for message in messages:
        markdown += ["## " + message["role"] + " · " + (message.get("timestamp") or ""), "", str(message["text"]), ""]
    (destination / "chat_transcript.md").write_text("\n".join(markdown), encoding="utf-8")
    print(f"Exported {len(messages)} public messages. Internal reasoning and private instructions excluded.")

if __name__ == "__main__": main()
