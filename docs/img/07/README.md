# 第 07 章图片记录

## 01 调试

[《调试》](../../07_in_practice/01_debugging.md)的 9 张教学图片按原文顺序排列，作者 Joey de Vries，翻译 Krasjet，校对 AoZhang。图中模型与工具界面归各自作者。按[固定底本](../../07_in_practice/coverage.md#第-22-批底本盘点历史)的 Git blob 核对原文件。

| 序号 | 本地文件 | 原图 | Git blob SHA-1 |
| ---: | --- | --- | --- |
| 1 | [debugging_glgeterror.png](01/debugging_glgeterror.png) | [docs/img/06/01/debugging_glgeterror.png](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/01/debugging_glgeterror.png) | `f23a237f550e9c7a4c47dcab5bad0fff3345eccf` |
| 2 | [debugging_debug_output.png](01/debugging_debug_output.png) | [docs/img/06/01/debugging_debug_output.png](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/01/debugging_debug_output.png) | `06814b8a260f0dbbaf300e75f7817ddd7e468cf8` |
| 3 | [debugging_debug_output_breakpoint.png](01/debugging_debug_output_breakpoint.png) | [docs/img/06/01/debugging_debug_output_breakpoint.png](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/01/debugging_debug_output_breakpoint.png) | `cecc965c7c241502f9cead591ff1a5a330ee6acc` |
| 4 | [debugging_glsl_output.png](01/debugging_glsl_output.png) | [docs/img/06/01/debugging_glsl_output.png](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/01/debugging_glsl_output.png) | `f600f3e0cbd6a616eba33c68ad4d6c122ff424b1` |
| 5 | [debugging_glsl_reference_compiler.png](01/debugging_glsl_reference_compiler.png) | [docs/img/06/01/debugging_glsl_reference_compiler.png](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/01/debugging_glsl_reference_compiler.png) | `26786688b8f7148d651e610ea057cbeb76cdd77b` |
| 6 | [debugging_fbo_output.png](01/debugging_fbo_output.png) | [docs/img/06/01/debugging_fbo_output.png](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/01/debugging_fbo_output.png) | `27f57c915f1bf7ac433d96e5d0ee5ef9ae630e12` |
| 7 | [debugging_external_renderdoc.png](01/debugging_external_renderdoc.png) | [docs/img/06/01/debugging_external_renderdoc.png](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/01/debugging_external_renderdoc.png) | `8527c1ca32b2fc914d78507facf718bac632c1e3` |
| 8 | [debugging_external_codexl.png](01/debugging_external_codexl.png) | [docs/img/06/01/debugging_external_codexl.png](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/01/debugging_external_codexl.png) | `9ca4d6c7c17dc4783150efc0d128348de80a2e0d` |
| 9 | [debugging_external_nsight.png](01/debugging_external_nsight.png) | [docs/img/06/01/debugging_external_nsight.png](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/img/06/01/debugging_external_nsight.png) | `cc4ae3bbd9403716760a116d2cd96b6fd6e6cf31` |

### 本仓库实测

第 23 批使用 Windows、MinGW GCC 和 [07_in_practice__01_debugging](../../../apps/07_in_practice/01_debugging/main.cpp) 采集 1080×600 客户区，模型为[自制背包](../../../assets/models/trail_pack/README.md)。Debug 与 Release 的对应帧一致。

- 第 2 页的[正面](01/lab_normals.png)和[背面](01/lab_rear.png)，左侧原始法线，右侧映射到颜色范围。
- 第 3 页的[附件预览](01/lab_fbo.png)，右上角显示着色器采样的法线纹理。
