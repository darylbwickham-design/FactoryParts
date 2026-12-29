'use strict';
const fs=require('node:fs'), path=require('node:path'), assert=require('node:assert/strict');
const crypto=require('node:crypto');
const root=path.resolve(__dirname,'..');
const read=f=>fs.readFileSync(path.join(root,f));
const {items}=require('../Developer/items.json');
const hashes=require('../Developer/item-art-sha256.json');
require('./generate.cjs');
assert.equal(items.length,532);
assert.equal(items.filter(i=>i.alias).length,492);
assert.deepEqual(['SOLID','LIQUID','GAS'].map(f=>items.filter(i=>i.form===f).length),[454,60,18]);
const plugin=JSON.parse(read('FactoryParts.uplugin'));
assert.deepEqual(plugin.Plugins.map(p=>p.Name),['SML']);
assert.equal(plugin.Modules.length,1);
assert.equal(plugin.VersionName,plugin.SemVersion+'-dev');
assert(plugin.Version>6 && plugin.SemVersion!=='0.4.1','The pre-item build must not satisfy new consumer requirements');
const lab=JSON.parse(read('Developer/PartsLab/PartsLab.uplugin'));
assert.equal(lab.Plugins.find(p=>p.Name==='FactoryParts')?.SemVersion,'^'+plugin.SemVersion);
require('./catalogue.cjs');
require('./consumer-rules.test.cjs');
const assets=fs.readdirSync(path.join(root,'Content'),{recursive:true}).filter(f=>f.endsWith('.uasset'));
assert.equal(assets.length,1087);
for(const [key,digest] of Object.entries(hashes)) {
    const bytes=read('Content/Works/'+key+'.uasset');
    assert.equal(crypto.createHash('sha256').update(bytes).digest('hex'),digest,key);
    const data=bytes.toString('latin1');
    assert(data.includes('/FactoryParts/Works/'+key),key);
    assert(!/\/(Highwater|FactoryIndustry|FactoryOutpost|FactoryAnomalies|FactorySounds)\//.test(data),key);
}
for(const i of items) for(const prefix of ['I_','SM_']) assert(hashes[prefix+i.art],i.id);
const fittings=JSON.parse(read('parts.json'));
assert.equal(Object.keys(fittings).length,8);
for(const name of Object.values(fittings)) assert(fs.existsSync(path.join(root,'Content/Works/'+name+'.uasset')));
const source=path.join(root,'Source/FactoryParts');
for(const file of fs.readdirSync(source,{recursive:true}).filter(f=>/\.(cpp|h|inl)$/.test(f))) {
    const code=fs.readFileSync(path.join(source,file),'utf8');
    assert(!/\/(Highwater|FactoryIndustry|FactoryOutpost|FactoryAnomalies|FactorySounds)\/|Register(Schematic|Recipe)\s*\(|public UGameWorldModule/.test(code),file);
}
console.log('PASS source, item payloads, mounts and eight fitting/finish IDs');
if(process.argv.includes('--stage')) {
    const q='.qa/Q/';
    // A previous cook can still have the same filenames and successful logs.
    for(const [src,dst] of [['Source','FactoryParts/Source'],['Developer/PartsLab','PartsLab'],['Content','FactoryParts/Content']]) {
        for (const file of fs.readdirSync(path.join(root,src),{recursive:true})) {
            const rel=path.join(src,file);
            if (!fs.statSync(path.join(root,rel)).isFile()) continue;
            assert(read(rel).equals(read(path.join(q,'Mods',dst,file))),'Stale stage input '+rel);
        }
    }
    assert(read('FactoryParts.uplugin').equals(read(q+'Mods/FactoryParts/FactoryParts.uplugin')),'Stale stage descriptor');
    assert(read(q+'PartsLab.log').includes('PartsLab extension, settings pages and campaign ID checks passed'),'Missing current PartsLab regression results');
    for(const platform of ['Windows','WindowsServer']) {
        const cooked=path.join(root,q,'Mods/FactoryParts/Saved/Cooked',platform,'FactoryGame/Mods/FactoryParts/Content');
        for(const asset of assets) for(const f of [asset,asset.replace(/\.uasset$/,'.uexp')]) {
            assert(fs.statSync(path.join(cooked,f)).size>0,f);
        }
        console.log(platform,assets.length,'packages and exports');
    }
    const mods=log=>Array.from(read(q+log+'.log').toString().matchAll(/Mounting Mod plugin (\w+)/g),m=>m[1]).sort();
    assert.deepEqual(mods('Standalone'),['FactoryParts','SML']);
    assert.deepEqual(mods('PartsLab'),['FactoryParts','PartsLab','SML']);
    for(const log of ['Standalone','PartsLab','Cook']) assert(read(q+log+'.log').includes('Success - 0 error(s)'),log);
    const report=read(q+'Saved/PartsLab.txt').toString();
    assert.equal(report,'PASS items=532 aliases=492 schematics=1 recipes=2 registeredItems=3');
    console.log(report);
}
