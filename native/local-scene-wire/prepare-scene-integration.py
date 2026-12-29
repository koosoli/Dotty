import pathlib,difflib,sys
p=pathlib.Path(__file__).parent
b=pathlib.Path(sys.argv[1]) if len(sys.argv)>1 else p.parent/'agent-preview23-persistence'
def modify(name,changes):
 orig=(b/name).read_text(encoding='utf-8-sig');s=orig
 for old,new in changes:
  assert s.count(old)==1,(name,old,s.count(old));s=s.replace(old,new)
 (p/(name+'.scene.patch')).write_text(''.join(difflib.unified_diff(orig.splitlines(True),s.splitlines(True),fromfile='a/'+name,tofile='b/'+name)),encoding='utf-8',newline='\n')
modify('local-panel.cpp',[
 ('reply_image,close_native','reply_image,scene_raster,close_native'),
 ('else if(op==L"reply_image")type=LocalOp::reply_image;', 'else if(op==L"reply_image")type=LocalOp::reply_image;else if(op==L"scene-raster")type=LocalOp::scene_raster;'),
 ('case LocalOp::reply_image:if(args.Size()!=1||args.GetNamedValue(L"capture").ValueType()!=JsonValueType::Boolean)return false;break;', 'case LocalOp::reply_image:if(args.Size()!=1||args.GetNamedValue(L"capture").ValueType()!=JsonValueType::Boolean)return false;break;\n    case LocalOp::scene_raster:if(args.Size()!=1||args.GetNamedArray(L"params").Size()<10||args.GetNamedArray(L"params").Size()>25)return false;break;')
])
modify('local-ui-bridge.js',[
 (' const api=Object.freeze({',' let sceneBusy=false;\n '+(p/'scene-raster-shim.js').read_text(encoding='ascii').strip()+'\n const api=Object.freeze({'),
 ('sceneRaster:nil,','sceneRaster,')
])
modify('preview-main.cpp',[
 ('#include "local-reply-image.hpp"','#include "local-reply-image.hpp"\n#include "local-scene-frame.hpp"'),
 ('   case LocalOp::reply_image:{','   case LocalOp::scene_raster:{auto input=dotty_local::SceneFrameRequest::parse(req->args);if((panel_->panel()==L"reply"||panel_->panel()==L"peek")&&input){try{local_reply(*req,input->render());}catch(...){local_reply(*req,JsonValue::CreateNullValue());}}else local_reply(*req,JsonValue::CreateNullValue());break;}\n   case LocalOp::reply_image:{')
])
print('wrote 3 narrow scene integration diffs')
