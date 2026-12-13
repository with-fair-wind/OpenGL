# 徒步背包

[模型加载示例](../../../apps/03_model_loading/03_model/main.cpp)第 1 页使用本仓库自制的 [OBJ](trail_pack.obj)、[MTL](trail_pack.mtl) 和六张 64 × 64 的二进制 PPM。几何由带圆角的包身、翻盖、侧袋、织带和扣件等 29 个部件构成，Y 轴向上，正面朝 +Z。每个部件都提供法线和一组 UV。贴图由基础色与重复织纹生成。教程中 Berk Gedik 的背包保留在[原例讲解](../../../docs/03_model_loading/03_model.md#和箱子模型告别)中。

| 材质 | 漫反射贴图 | 镜面贴图 | 高光指数 |
| --- | --- | --- | --- |
| canvas | `pine.ppm` | `woven.ppm` | 12 |
| flap | `./pine.ppm` | `woven.ppm` | 20 |
| webbing | `slate.ppm` | `woven.ppm` | 8 |
| leather | `tan.ppm` | `woven.ppm` | 28 |
| brass | `gold.ppm` | `polished.ppm` | 68 |

保留包身与翻盖的两种相对路径写法，便于检查路径规范化。两者共享相同的图像，但高光指数不同。以本仓库 Assimp 配置导入时，29 个网格各引用两张图，6 次文件上传和 52 次缓存命中合计 58 次引用。
