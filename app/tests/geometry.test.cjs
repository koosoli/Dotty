const {test}=require('node:test'),assert=require('node:assert/strict');
const {footprint,windowDimensions,maxPanelHeight}=require('../geometry.cjs');
const work={width:1920,height:1080};
test('avatar actual scale remains constant while panel opens and closes',()=>{for(const size of [50,75,100,150]){const a=footprint(size);assert.deepEqual(windowDimensions('none',size,[144,193],work),a);for(const panel of ['chat','peek','reply','settings','brain','coding'])assert.equal(windowDimensions(panel,size,[410,545],work).height-a.height,545-106);}});
test('larger mascot gets its full footprint while the panel keeps its independently saved space',()=>{assert.equal(windowDimensions('reply',150,[410,545],work).height,729);assert.equal(windowDimensions('reply',50,[410,545],work).height,536);assert.equal(maxPanelHeight(150,1080),896);});
test('small work area clamps window dimensions without reducing avatar scale',()=>{const small={width:320,height:400};assert.deepEqual(windowDimensions('settings',100,[440,625],small),{width:320,height:400});assert.equal(footprint(100).height,193);});

test('expanded clamped bubble hops from the previous footer, bounded by new space',()=>{const {hopOffset}=require('../geometry.cjs');assert.deepEqual(hopOffset({x:0,y:0,width:144,height:193},{x:0,y:0,width:410,height:500}),{x:-160,y:-160});assert.equal(hopOffset({x:320,y:300,width:144,height:193},{x:54,y:0,width:410,height:493}),null);assert.deepEqual(hopOffset({x:10,y:10,width:144,height:193},{x:10,y:10,width:150,height:200}),{x:-6,y:-7});});
