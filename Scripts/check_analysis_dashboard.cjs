// Offline report: execute every view, filter and CSV export without a browser dependency.
const fs=require('fs'),vm=require('vm'),assert=require('assert');
const html=fs.readFileSync(process.argv[2],'utf8'),script=[...html.matchAll(/<script>([\s\S]*?)<\/script>/g)];assert.equal(script.length,1);
const elements=new Map();let clicks=0;
const document={getElementById(id){if(!elements.has(id))elements.set(id,{value:'',innerHTML:'',children:[],appendChild(o){this.children.push(o);if(!this.value)this.value=o.value},addEventListener(){}});return elements.get(id)},createElement(tag){return {value:'',textContent:'',click(){clicks++}}}};
const context=vm.createContext({document,Blob,URL,setTimeout:fn=>fn()});vm.runInContext(script[0][1],context);
for(const option of document.getElementById('table').children){document.getElementById('table').value=option.value;vm.runInContext('render()',context);assert.ok(document.getElementById('body').innerHTML.includes('<tbody>'));document.getElementById('export').onclick()}
document.getElementById('search').value='<script>missing</script>';vm.runInContext('render()',context);assert.ok(!document.getElementById('body').innerHTML.includes('<script>'));
console.log(JSON.stringify({passed:true,views:clicks,filter_and_csv:true}));
