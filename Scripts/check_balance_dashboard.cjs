// Exercise every offline view and CSV export without a browser dependency.
const fs=require('fs'),vm=require('vm'),assert=require('assert');
const html=fs.readFileSync(process.argv[2],'utf8');
const scripts=[...html.matchAll(/<script>([\s\S]*?)<\/script>/g)];assert.equal(scripts.length,1);
const elements=new Map();const defaults={view:'stages',density:'1',metric:'dps60',search:''};
const document={getElementById(id){if(!elements.has(id))elements.set(id,{value:defaults[id]||'',innerHTML:'',textContent:'',addEventListener(){}});return elements.get(id)},createElement(){return {click(){}}}};
const context=vm.createContext({document,Blob,URL,setTimeout:fn=>fn()});vm.runInContext(scripts[0][1],context);
let checked=0;
for(const view of ['stages','marginal','budgets','moving','experiments','support'])for(const n of ['1','3','4','6','8','12']){
 document.getElementById('view').value=view;document.getElementById('density').value=n;vm.runInContext('render()',context);
 assert.ok(document.getElementById('table').innerHTML.includes('<tbody>'));
 assert.ok(document.getElementById('chart').innerHTML.includes(view==='support'?'<text':'<circle'));
 document.getElementById('export').onclick();checked++;
}
document.getElementById('search').value='<script>missing</script>';vm.runInContext('render()',context);
assert.ok(!document.getElementById('table').innerHTML.includes('<script>'));
console.log(JSON.stringify({passed:true,views:checked,csv_export:true,search_escaped:true}));
