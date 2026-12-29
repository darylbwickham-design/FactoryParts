// Optional historical reconstruction. Active consumers no longer own item data.
'use strict';
const fs = require('node:fs'), path = require('node:path'), assert = require('node:assert/strict');
const root = path.resolve(__dirname, '..');
const read = f => fs.readFileSync(path.join(root, f),'utf8').replace(/\r/g,'');
const args = process.argv.slice(2);
const docsFile = args.find(a=>!a.startsWith('--'));
if (!docsFile) {
    assert(!args.length,'Historical import requires the CL 588266 en-US.json file');
    require('./check-consumers.cjs').checkConsumers();
    return;
}
const revision = '0a52f99755444eb1296ec5fe7f32d719cb702a0b';
const original = file => require('node:child_process').execFileSync('git',
    ['show', revision+':Modules/'+file], {cwd:root, encoding:'utf8', maxBuffer:8*1024*1024}).replace(/\r/g,'');
const source = 'Overtime/Source/Highwater/Private/';
const code = original(source+'WorksCatalog.cpp');
const bindings = original(source+'CampaignRecipeBindings.inl');
const routes = original('FactoryIndustry/Source/FactoryIndustry/Private/IndustryRecipeValues.inl');
const buf = fs.readFileSync(docsFile);
const docs = JSON.parse(buf.toString(buf[0]===255?'utf16le':'utf8').replace(/^\uFEFF/,''));
const vanilla = new Map(docs.flatMap(g=>g.Classes).map(c=>[c.ClassName,c]));
const bases = new Map(Array.from(code.matchAll(/UClass\* (Base\w+)=LoadClass<\w+>\(nullptr,TEXT\("([^"]+)"\)/g),m=>[m[1],m[2]]));
const data = new Map();
for(const [,cls,base,art,name,desc,type] of code.matchAll(/GetMutableDefault<(UHWPart\w+)>\(\)->Setup\((\w+),TEXT\("(\w+)"\),TEXT\("([^"]+)"\),TEXT\("([^"]+)"\)(?:,(\d))?\);/g))
    data.set(cls,{peer:bases.get(base),art,name,desc,form:['SOLID','LIQUID','GAS'][type||0],ore:!type});
data.set('UHWCassiterite',{peer:bases.get('BaseBandedore'),art:'P_V3_Cassiterite',name:'Cassiterite',
    desc:code.match(/<UHWCassiterite>\(\)->Setup\(BaseBandedore,TEXT\("([^"]+)"\)/)[1],form:'SOLID',ore:true});
for(const [,peer,cls,name,desc,art] of code.matchAll(/Origin=LoadClass<UFGItemDescriptor>\(nullptr,TEXT\("([^"]+)"\).*?GetMutableDefault<(UHWProduct\w+)>\(\)->Fabricate\(Origin,TEXT\("([^"]+)"\),TEXT\("([^"]+)"\),TEXT\("(\w+)"\)/g))
    data.set(cls,{peer,art,name,desc});
const aliases = new Map(Array.from(bindings.matchAll(/IndustryBindings.Add\(TEXT\("([^"]+)"\),(UHW\w+)::StaticClass/g),m=>[m[2],m[1]]));
const items = read('../../Sol-Handoff/item-art.csv').trim().split('\n').slice(1).map(line=>{
    const [kind,key,cls,title,mesh,icon] = line.split(',');
    const row = data.get(cls);
    assert(row && row.peer,cls);
    const {peer,art,name,desc,ore} = row;
    assert.equal(mesh,'SM_'+art); assert.equal(icon,'I_'+art);
    for(const a of [mesh,icon]) assert(fs.existsSync(path.join(root,'Content/Works',a+'.uasset')),a);
    const stock = vanilla.get(peer.split('.').at(-1));
    const product = kind==='product';
    if(product || ore) assert(stock,peer);
    const family = product?'Product':'Material';
    const id = 'FactoryParts.'+family+'.'+key;
    const alias = aliases.get(cls);
    if(alias) assert.equal(alias,id.replace('FactoryParts','FactoryIndustry'));
    assert.equal(routes.includes('"'+id.replace('FactoryParts','FactoryIndustry')+'"'),!!alias,id);
    const form = row.form || stock.mForm.slice(3);
    const stack = product?stock.mStackSize.slice(3):form==='SOLID'?'BIG':'FLUID';
    const physical = {};
    if(ore || product) {
        if(+stock.mRadioactiveDecay) physical.radiation = +stock.mRadioactiveDecay;
        if(+stock.mEnergyValue) physical.energy = +stock.mEnergyValue;
    }
    return {id,alias,classPath:'/Script/FactoryParts.FP'+family+'_'+key,legacy:'/Script/Highwater.'+cls.slice(1),
        name,description:desc,form,stack,...physical,peer,art};
});
assert.equal(items.length,532); assert.equal(data.size,items.length);
console.log(items.length,'items,',items.filter(i=>i.alias).length,'bound,',Object.fromEntries(['SOLID','LIQUID','GAS'].map(f=>[f,items.filter(i=>i.form===f).length])));
const json=JSON.stringify({schema:1,apiMajor:1,minApiMinor:1,contentRevision:1,items},null,2)+'\n';
// Recovery is deliberately separate from the maintained catalogue.
if(args.includes('--write')) {
    fs.mkdirSync(path.join(root,'.qa'),{recursive:true});
    fs.writeFileSync(path.join(root,'.qa/recovered-items.json'),json);
    console.log('Wrote .qa/recovered-items.json for manual comparison');
}
assert(read('Developer/items.json')===json,'Catalogue differs from pinned historical import. Review before changing IDs.');
require('./check-consumers.cjs').checkConsumers();
