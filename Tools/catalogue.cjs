'use strict';
const fs=require('node:fs'), path=require('node:path'), assert=require('node:assert/strict');
const {items}=require('../Developer/items.json');
const root=path.join(__dirname,'../Developer/Wiki');
const code=s=>'\x60'+s+'\x60';
const pages=[['Materials-A-C',/^FactoryParts\.Material\.[A-C]/i],
             ['Materials-D',/^FactoryParts\.Material\.D/i],
             ['Materials-E-P',/^FactoryParts\.Material\.[E-P]/i],
             ['Materials-Q-Z',/^FactoryParts\.Material\.[Q-Z]/i],
             ['Products',/^FactoryParts\.Product\./i]];
let total=0;
for(const [page,re] of pages){
    const rows=items.filter(i=>re.test(i.id));
    total+=rows.length;
    const lines=['[Catalogue](Catalogue) · [API](Reference) · [Recipes](Recipes)','',
        '## '+page.replaceAll('-',' ')+' ('+rows.length+')','',
        'Search this page by ID or display name. Stack values are EStackSize suffixes. Class paths are native. Use these for either side of a compatible recipe. A blank alias means there was no prior Industry binding.','',
        '| Item | Stable ID | Native class | Form | Stack | Alias |',
        '|---|---|---|---|---|---|'];
    for(const i of rows) lines.push('| '+[i.name,code(i.id),code(i.classPath),i.form,i.stack,i.alias?code(i.alias):''].join(' | ')+' |');
    const body=lines.join('\n')+'\n',file=path.join(root,page+'.md');
    if(process.argv.includes('--write')) fs.writeFileSync(file,body);
    else assert.equal(fs.readFileSync(file,'utf8').replace(/\r/g,''),body,page);
    console.log(page,rows.length);
}
assert.equal(total,items.length);
