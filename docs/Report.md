# Solar System｜计算机图形学课程报告

## 1. 引言

《Solar System》是一款用 C++ 和 Direct3D 12 开发的第一人称探索游戏，灵感来自《星际拓荒》（Outer Wilds）。玩家可以在 Earth 的球面上行走和跳跃，观察太阳、月亮和星空。

<img src="assets/image-20261213173604430.png" alt="Solar System gameplay" style="zoom:50%;" />

*图 1　游戏运行画面。右侧的 Moon 使用了法线贴图。*

## 2. 技术实现

### 2.1 从关卡文件到画面

#### 2.1.1 关卡文件

关卡文件中的配置规则如下，首先如果只是单独放置一个模型，规则如下

```text
# 放置一个物体
<类型> dir <x y z> [height <h>] [yaw <角度>] scale <sx sy sz> [资源字段]
```

例如，在 Earth 上放置一只霸王龙。

```text
# file: resources/levels/solar_system.lvl

character dir -1 3 0 yaw -0.79 scale 0.01 0.01 0.01 model resources/models/TRex.gem texture resources/models/Textures/T-rex_Base_Color_alb.png collider -130 0 -110 130 460 115
```

这条记录沿 `dir -1 3 0` 指定的方向放置霸王龙，绕局部上轴旋转 −0.79 弧度，三个轴均缩放为原尺寸的 0.01 倍。记录还指定了模型、颜色贴图和碰撞盒。

另外，如果希望随机散布一些mesh，例如 grass，配置规则如下：

```text
# 随机散布一批物体
<类型> count <数量> [seed <整数>] [height <h>] [scale <s> 或 scale_range <最小值 最大值>] [资源字段]
```

例如，在 Earth 上随机散布草。

```text
# file: resources/levels/solar_system.lvl

grass count 720 seed 33 scale_range 1.2 2.1 texture resources/textures/grass_albedo.png
```

这条记录生成 720 片草。`seed 33` 让每次加载得到同样的分布，每片草在 1.2 到 2.1 之间随机选一个等比缩放值，整批共用 `grass_albedo.png`。

#### 2.1.2 生成场景

玩家出生点和地表摆放共用 Earth 的球心 `c` 与半径 `R`。地表物体沿径向 `u` 放在离地高度 `h` 处，径向也是它的局部上轴。

$$
\mathbf{p}=\mathbf{c}+(R+h)\,\mathbf{u}
$$

`surfaceWorldMatrix()` 用径向建立局部坐标系，将公式算出的位置与配置中的旋转、缩放组合成世界矩阵。后续通过该矩阵可以将模型局部顶点转换到世界坐标顶点。

```cpp
// file: gameplay/LevelLoader.cpp | LevelObjectDesc::surfaceWorldMatrix

// find the position along the local up axis.
const Vec3 up = surfaceDir.normalize();
const Vec3 pos = center + up * (radius + height);

// build the two axes along the surface.
const Vec3 right = Cross(up, kWorldForward).normalize();
const Vec3 forward = Cross(right, up);
// combine scale, yaw, and surface placement.
return Matrix::fromBasis(right, up, forward, pos) * Matrix::rotationY(yaw) * Matrix::scaling(scale);
```

#### 2.1.3 加载资源并绘制

天体、草和天空球使用程序生成的网格，树、兔子和霸王龙使用 `.gem` 模型。初始化时上传网格和实例数据，贴图按路径缓存。可碰撞物体的包围盒同时交给 `GameScene`。

每帧用相机和动画的当前状态绘制场景。渲染器按自发光、不透明、草和天空的顺序记录绘制命令，最后由 `finishFrame()` 提交给 GPU 并呈现。

```mermaid
flowchart TD
    A["Level file"] --> B["LevelLoader"]
    B --> C["Scene setup"]
    C --> D["Meshes, textures and instances"]
    C --> E["Collision boxes"]
    D --> F["Draw commands"]
    G["Camera and animation"] --> F
    F --> H["GPU renders the frame"]
```

### 2.2 每帧更新

`GameSceneImpl::update()` 先更新玩家，再把新位置交给角色判断是否吼叫。相机也使用这一帧的玩家姿态，最后将新的观察投影矩阵存到 `viewProj_`。

```cpp
// file: gameplay/GameScene.cpp | function: GameSceneImpl::update

time_ = totalTime;
// update the player before the character and camera.
player_.update(dt, obstacles_);
// use the new player position to trigger animation.
renderer_.updateCharacters(dt, player_.eyePosition());
// build the camera from the player pose.
camera_.setPose(player_.eyePosition(), player_.viewForward(), player_.up());
// update viewProjection Matrix using updated info.
viewProj_ = camera_.viewProjMatrix();
```

#### 2.2.1 第一人称相机与球面移动

玩家在星球表面进行移动过程中基于当前球面局部坐标系，沿着坐标轴方向移动后，要保持局部坐标系的 up 方向平行于星球球心指向玩家的方向，否则在后续移动中会逐渐离开星球表面。如下图中，沿着切线移动之后，需要将玩家局部坐标系调整回星球表面。

具体实现是，WASD 根据脚下的切平面生成目标 `q`。为了保持离地高度，将目标投回移动前到球心 `c` 的距离 `r`。
$$
\begin{aligned}
\mathbf{q} &= \mathbf{p} + \Delta\mathbf{p} \\
r &= \lVert \mathbf{p} - \mathbf{c} \rVert \\
\mathbf{p}' &= \mathbf{c} + r\,\frac{\mathbf{q} - \mathbf{c}}{\lVert \mathbf{q} - \mathbf{c} \rVert}
\end{aligned}
$$

![Move on the surface](assets/image-20261213172432421.png)

*图 2　球面移动的切向位移与径向投影。*

代码实现如下，`moveOnSfurface` 方法会在计算得到新的坐标之后，将其调整使其回到球体表面。

```cpp
// file: gameplay/Player.cpp | function: Player::moveOnSurface

// direction: p -> q
const Vec3 movementDir = (forward_ * forwardInput + right * rightInput).normalize();
const Vec3 movementOffset = movementDir * (walkSpeed * dt);

// direction: c -> p
const Vec3 previousOffsetDir = position_ - surfaceCenter_;
// direction: c -> q
const Vec3 currentOffsetDir = previousOffsetDir + movementOffset;

// restore the length of the offset to previousOffsetDir's length.
// p' = normalize(cq) * r + c
const Vec3 nextPos = surfaceCenter_ + currentOffsetDir.normalize() * previousOffsetDir.length();
```

计算得到新的球表面坐标之后，计算得到新的球面局部坐标轴。

```cpp
// file: gameplay/Player.cpp | function: Player::alignTangentFrame

// make sure up_ points away from the planet's center
up_ = (position_ - surfaceCenter_).normalize();      
// make sure forward is tangent to the surface
forward_ = (forward_ - up_ * Dot(forward_, up_)).normalize(); 
bodyRight_ = (bodyRight_ - up_ * Dot(bodyRight_, up_)).normalize();
```



#### 2.2.2 OBB 碰撞检测与响应

`OBB::fromBounds()` 将模型包围盒变换到世界空间，使盒子随模型旋转。树和霸王龙使用关卡指定的碰撞盒，兔子使用模型的包围盒。

分离轴定理（SAT）检查两个盒子在候选轴上的投影。测试轴来自两个盒子的 6 条局部轴及最多 9 条叉积轴。任意一条轴上的投影分离，两个盒子便不重叠。公式中的 `eᵢ` 和 `uᵢ` 分别为盒子的半长和局部轴，`a` 为测试轴。

$$
\begin{aligned}
r(\mathbf{a}) &= \sum_{i=1}^{3} e_i\,\left|\mathbf{u}_i \cdot \mathbf{a}\right| \\
\left|(\mathbf{c}_B-\mathbf{c}_A)\cdot\mathbf{a}\right| &\ge r_A(\mathbf{a})+r_B(\mathbf{a})
\end{aligned}
$$

`Player::isBlocked()` 检查候选位置的玩家 OBB。切向受阻时取消移动，径向受阻时清零径向速度。下落受阻还会将玩家标为着地。

```mermaid
flowchart TD
    A["Proposed player position"] --> B["Build player OBB"]
    B --> C{"Overlaps an obstacle?"}
    C -->|No| D["Accept proposed position"]
    C -->|Yes| E["Reject movement step"]
```

<img src="assets/image-20261213172752505.png" alt="T-Rex collision box in a debug build" style="zoom:50%;" />

*图 3　霸王龙的调试碰撞盒。*

#### 2.2.3 骨骼动画与玩家交互

玩家进入霸王龙周围 10 个单位的范围时触发一次吼叫。动画结束后回到待机，持续留在范围内不会再次触发。

```mermaid
stateDiagram-v2
    [*] --> Idle
    Idle --> Roar: Player enters range
    Roar --> Idle: Clip ends
```

CPU 用线性插值计算骨骼的位置和缩放，用四元数 SLERP 插值旋转。再组合骨骼层级的变换、逆绑定矩阵和模型的全局逆变换，得到蒙皮矩阵。GPU 按四根骨骼的权重 `wᵢ` 混合变换 `Mᵢ`，用于计算顶点的新位置。

$$
\mathbf{p}_{\mathrm{skin}} = \sum_{i=1}^{4} w_i\,M_i\,\mathbf{p}
$$

顶点着色器从 `BoneIds` 取出对应矩阵，再用 `BoneWeights` 加权得到 `skin`。后续用 `skin` 变换顶点位置和法线。

```hlsl
// file: resources/shaders/lit_animated_vs.txt | function: VS

// blend four bone transforms using the vertex weights.
float4x4 skin = bones[input.BoneIds.x] * input.BoneWeights.x;
skin += bones[input.BoneIds.y] * input.BoneWeights.y;
skin += bones[input.BoneIds.z] * input.BoneWeights.z;
skin += bones[input.BoneIds.w] * input.BoneWeights.w;
```

### 2.3 场景渲染

#### 2.3.1 纹理与光照

顶点依次经过世界变换 `W`、观察变换 `V` 和投影变换 `P`。光栅化插值 UV、世界坐标和法线，供像素着色使用。

$$
\mathbf{p}_{\mathrm{clip}} = P\,V\,W\,\mathbf{p}_{\mathrm{local}}
$$

像素着色器以颜色贴图为底色，用法线 `N` 与光照方向 `L` 的点积计算漫反射。Blinn–Phong 高光使用半程向量 `H`，其中 `V` 是片元指向相机的方向。

$$
\mathbf{H} = \operatorname{normalize}(\mathbf{L}+\mathbf{V})
$$

Sun 直接输出自发光颜色。其他受光物体用 CPU 提供的日照方向计算漫反射。这段代码从 UV 采样底色，将受光强度和环境光合成 `diffuse`，后续再叠加高光。

```hlsl
// file: resources/shaders/lit_textured_ps.txt | function: PS

// sample the base color and apply the tint.
const float3 albedo = tex.Sample(samplerLinear, input.UV).rgb * tint.rgb;
const float3 N = normalize(input.Normal);
// use the light angle to compute diffuse light.
const float ndotl = max(dot(N, lightDir), 0.0f);
const float3 diffuse = (albedo / PI) * (lightColor * ndotl + ambient);
```

#### 2.3.2 不透明网格

不透明材质关闭颜色混合，使用 `LESS` 深度比较。通过测试的片元写入颜色和深度，挡住后方表面。

#### 2.3.3 实例化渲染

树、兔子和草按材质、模型和贴图分批。同批实例共享网格缓冲，各自的世界矩阵从实例缓冲读取。`DrawIndexedInstanced()` 接收子网格的索引数和批次的实例数，一次绘制该子网格的所有实例。

```cpp
// file: src/model/Mesh.cpp | function: Alder::Mesh::draw

// draw this submesh for all instances in the batch.
g_pipeline.getCommandList()->DrawIndexedInstanced(numMeshIndices, instanceCount, 0, 0, 0);
```

#### 2.3.4 法线贴图

Moon 使用 `moon_normal.png` 提供表面法线细节。像素着色器解码贴图得到切线空间法线 `nₛ`，再用切线 `T`、副切线 `B` 和原始法线 `N₀` 将它转换到世界空间，用于漫反射和高光计算。

$$
\begin{aligned}
\mathbf{n}_s &= 2\,\mathbf{rgb} - (1,1,1) \\
\mathbf{n}_w &= \operatorname{normalize}(n_{s,x}\mathbf{T}+n_{s,y}\mathbf{B}+n_{s,z}\mathbf{N}_0)
\end{aligned}
$$

```mermaid
flowchart LR
    A["Normal map RGB"] --> B["Tangent-space normal"]
    C["Vertex normal and tangent"] --> D["World-space TBN frame"]
    B --> E["World-space shading normal"]
    D --> E
```

光栅化插值后，切线与法线可能失去垂直关系。像素着色器先把切线重新正交化，再用切线的 `w` 分量确定副切线朝向，最后用这三个方向把贴图样本变成光照所用的 `N`。

```hlsl
// file: resources/shaders/lit_normal_ps.txt | function: PS

const float3 baseN = normalize(input.Normal);
// make the tangent perpendicular to the normal.
const float3 T = normalize(input.Tangent.xyz - baseN * dot(baseN, input.Tangent.xyz));
// use the tangent sign to set the bitangent direction.
const float3 B = cross(baseN, T) * input.Tangent.w;
// decode the map and convert the normal to world space.
const float3 sampleN = normalTex.Sample(samplerLinear, input.UV).rgb * 2.0f - 1.0f;
const float3 N = normalize(T * sampleN.x + B * sampleN.y + baseN * sampleN.z);
```

#### 2.3.5 草的顶点着色器动画

顶点着色器用正弦函数计算沿风向 `d` 的摆动。高度权重 `1 − v` 让草根固定、草尖摆幅最大，各实例的初相位 `φᵢ` 则让摆动错开。

$$
\Delta\mathbf{p}_{xz} = (1-v)\,A\sin(\omega t+\phi_i)\,\mathbf{d}
$$

`grass_wind_vs.txt` 用 UV 高度和实例相位计算每个顶点的摆幅，再把偏移加到局部 `xz` 坐标上。偏移后的顶点才应用实例的世界矩阵。

```hlsl
// file: resources/shaders/grass_wind_vs.txt | function: VS

// keep the base still and let the tip sway.
const float height = 1.0f - input.UV.y;
// offset the sway for each grass instance.
const float sway = swayAmp * sin(time * swaySpeed + input.Phase);
pos.xz += windDir * (height * sway);
```

#### 2.3.6 草的 Alpha 测试

草使用矩形面片，叶片轮廓来自贴图的 Alpha。`alpha_test_ps.txt` 用 `discard` 丢弃 Alpha 小于 0.5 的片元，保留的片元继续着色和深度测试。

```hlsl
// file: resources/shaders/alpha_test_ps.txt | function: PS

const float4 albedo = tex.Sample(samplerLinear, input.UV);

// drop fragments outside the grass shape.
if (albedo.a < 0.5f) discard;
```

草面片双面可见，背面着色时翻转法线。

#### 2.3.7 天空球

天空球只跟随相机旋转。为了把星空放在场景之后，顶点着色器令裁剪空间的 `z` 等于 `w`，使透视除法后的深度为 1。

$$
z_{\mathrm{ndc}}=\frac{z_{\mathrm{clip}}}{w_{\mathrm{clip}}}=1
$$

`output.Pos` 用 `xyww` 保留屏幕位置所需的 `x`、`y` 和 `w`，把深度分量替换为 `w`。

```hlsl
// file: resources/shaders/skybox_vs.txt | function: VS

// set sky depth to 1 after the perspective divide.
output.Pos = clipPos.xyww;
```

天空最后绘制，使用 `LESS_EQUAL` 且关闭深度写入，只填充未被场景覆盖的位置。

## 3. 性能评估



## 4. 局限性



## 5. 反思



## 6. 结论

《Solar System》把球面关卡加载、第一人称移动、角色交互和 Direct3D 12 渲染接入同一游戏循环。关卡文件决定场景布局，每帧更新的玩家和相机状态决定角色反应与最终画面。
