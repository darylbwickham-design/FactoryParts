// Maintainer-only import from the combined modular checkout and CL 588266 Docs.
'use strict';
const fs = require('node:fs'), path = require('node:path'), assert = require('node:assert/strict');
const root = path.resolve(__dirname, '..');
const read = f => fs.readFileSync(path.join(root, f),'utf8').replace(/\r/g,'');
const source = '../Overtime/Source/Highwater/Private/';
const code = read(source+'WorksCatalog.cpp');
const bindings = read(source+'CampaignRecipeBindings.inl');
const routes = read('../FactoryIndustry/Source/FactoryIndustry/Private/IndustryRecipeValues.inl');
const buf = fs.readFileSync(process.argv[2]);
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
    for(const a of [mesh,icon]) assert(fs.existsSync(path.join(root,'../FactoryIndustry/Content/Works',a+'.uasset')),a);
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
if(process.argv.includes('--write')) fs.writeFileSync(path.join(root,'Developer/items.json'),json);
else assert(read('Developer/items.json')===json,'Catalogue drift');
