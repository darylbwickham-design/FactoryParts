// Read-only, combined checkout only. Never regenerate Parts from a consumer.
'use strict';
const fs = require('node:fs'), path = require('node:path'), assert = require('node:assert/strict');
const {items} = require('../Developer/items.json');
const keys = new Map(), classes = new Set(), legacy = new Map();
for (const item of items) {
    keys.set(item.id,item);
    if (item.alias) keys.set(item.alias,item);
    classes.add(item.classPath);
    legacy.set(item.legacy,item);
}
function checkRecipes(text, source) {
    const refs = new Set(Array.from(text.matchAll(/"((?:FactoryIndustry|FactoryParts)\.(?:Material|Product)\.[^"]+)"/g), m=>m[1]));
    assert(refs.size,source+' has no recognized item keys');
    for (const id of refs) assert(keys.has(id),source+' unknown recipe item '+id);
    return refs;
}
function checkBindings(text) {
    const bound = new Set();
    for (const [,id,cls] of text.matchAll(/IndustryBindings\.Add\(\s*TEXT\("((?:FactoryIndustry|FactoryParts)\.(?:Material|Product)\.[^"]+)"\),\s*U(\w+)::StaticClass/g)) {
        const item=keys.get(id);
        assert(item && (item.legacy==='/Script/Highwater.'+cls || item.classPath==='/Script/FactoryParts.'+cls),'Incorrect item binding '+id+' -> '+cls);
        assert(!bound.has(id),'Duplicate binding '+id);
        bound.add(id);
    }
    return bound;
}
function checkRedirects(text) {
    const seen=new Set();
    for (const [,oldId,current] of text.matchAll(/TEXT\("([^"]+)"\),\s*TEXT\("([^"]+)"\)/g)) {
        assert.equal(legacy.get(oldId)?.classPath,current,'Unexpected stock redirect '+oldId+' -> '+current);
        assert(!seen.has(oldId),'Duplicate stock redirect '+oldId);
        seen.add(oldId);
    }
    assert(seen.size,'Empty or unrecognized stock redirect table');
    return seen.size;
}
function checkClasses(text, file) {
    const refs = new Set();
    for (const [,name] of text.matchAll(/\bU(FP(?:Product|Material)_\w+)::StaticClass\b/g)) {
        assert(classes.has('/Script/FactoryParts.'+name),file+' unknown Parts class '+name);
        refs.add(name);
    }
    return refs;
}
function checkTables(campaignText,industryText) {
    // Industry's provider-based checkout has retired the global recipe table.
    // Older consumers only have that table. Validate every table that is present.
    assert(campaignText!==null || industryText!==null,'No campaign or legacy Industry recipe table in this checkout');
    const industry=industryText===null?null:checkRecipes(industryText,'Industry');
    const active=campaignText===null?industry:checkRecipes(campaignText,'Campaign');
    return {industry,active};
}
function checkConsumers() {
    const modules=path.resolve(__dirname,'../..');
    const campaign=path.join(modules,'Overtime/Source/Highwater/Private');
    const read=f=>fs.readFileSync(path.join(campaign,f),'utf8');
    const optional=file=>fs.existsSync(file)?fs.readFileSync(file,'utf8'):null;
    const {industry,active}=checkTables(optional(path.join(campaign,'CampaignRecipes.inl')),
        optional(path.join(modules,'FactoryIndustry/Source/FactoryIndustry/Private/IndustryRecipeValues.inl')));
    const bound=checkBindings(read('CampaignRecipeBindings.inl'));
    const catalog=read('WorksCatalog.cpp');
    const dynamic=/UFactoryItemLibrary::(?:FindItem|ResolveAmounts)\s*\(/.test(catalog);
    if (!dynamic) for (const id of active) assert(bound.has(id),'Missing campaign binding '+id);
    const direct=new Set();
    for (const f of fs.readdirSync(campaign,{recursive:true}).filter(f=>/\.(cpp|h|inl)$/.test(f)))
        for (const cls of checkClasses(read(f),f)) direct.add(cls);
    const redirectPath='CampaignStockRedirects.inl';
    const redirects=fs.existsSync(path.join(campaign,redirectPath))?checkRedirects(read(redirectPath)):0;
    console.log('PASS legacy Industry table',industry?.size??'absent','Campaign keys',active.size,'direct classes',direct.size,
        'explicit bindings',bound.size,'runtime lookup',dynamic,'stock redirects',redirects);
}
module.exports={checkConsumers,checkTables,checkRecipes,checkClasses,checkBindings,checkRedirects};
if (require.main===module) checkConsumers();
