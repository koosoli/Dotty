const {test}=require('node:test'),assert=require('node:assert/strict');
const {loadCore}=require('../core.cjs'),g=require('../geometry.cjs'),ref=require('../geometry-reference.cjs');
test('compiled Blood geometry matches the JS reference on a deterministic grid',()=>{
 const e=loadCore();for(const key of ['dotty_footprint_axis','dotty_window_width','dotty_window_height','dotty_max_panel_height'])assert.equal(typeof e[key],'function');
 let cases=0;for(let size=50;size<=150;size++){
  const a=ref.footprint(size);assert.deepEqual(g.footprint(size),a);assert.equal(e.dotty_footprint_axis(size,144),a.width);assert.equal(e.dotty_footprint_axis(size,193),a.height);
  for(const area of [{width:1,height:1},{width:320,height:400},{width:1920,height:1080},{width:3440,height:1440}]){
   assert.equal(g.maxPanelHeight(size,area.height),ref.maxPanelHeight(size,area.height));
   for(const panel of ['none','chat','peek','reply','settings','brain','coding','history'])for(const dim of [[50,50],[290,215],[410,545],[455,745],[1100,1100]]){
    const expected=ref.windowDimensions(panel,size,dim,area);assert.deepEqual(g.windowDimensions(panel,size,dim,area),expected);
    assert.equal(e.dotty_window_width(a.width,dim[0],area.width,panel==='none'?0:1),expected.width);assert.equal(e.dotty_window_height(a.height,dim[1],area.height,panel==='none'?0:1),expected.height);cases++;
   }
  }
 }assert.equal(cases,16160);
});
test('fractional and out-of-domain inputs stay on the original geometry contract',()=>{for(const size of [50.5,75.2,0,-1,10001]){assert.deepEqual(g.footprint(size),ref.footprint(size));assert.equal(g.maxPanelHeight(size,399.7),ref.maxPanelHeight(size,399.7));}});
