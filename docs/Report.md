# Solar System｜计算机图形学课程报告

## 1. 引言

《Solar System》是一款用 C++ 和 Direct3D 12 开发的第一人称探索游戏，灵感来自《星际拓荒》（Outer Wilds）。玩家可以在 Earth 的球面上行走和跳跃，观察太阳、月亮和星空。

<img src="assets/image-20261213173604430.png" alt="Solar System gameplay" style="zoom:50%;" />

*图 1　游戏运行画面。*

## 2. 技术实现

### 2.1 从关卡文件到画面

#### 2.1.1 关卡文件

单独摆放物体时，用 `dir` 指定从球心指向它的方向。

```text
# Place one object
<类型> dir <x y z> [height <h>] [yaw <角度>] scale <sx sy sz> [资源字段]
```

例如，在 Earth 上放置一只霸王龙。

```text
# File: resources/levels/solar_system.lvl

character dir -1 3 0 yaw -0.79 scale 0.01 0.01 0.01 model resources/models/TRex.gem texture resources/models/Textures/T-rex_Base_Color_alb.png collider
```

这条记录把霸王龙放在从球心出发的 `(-1, 3, 0)` 方向上。它绕自己的上轴转动 −0.79 弧度，整体缩小到原尺寸的 0.01 倍。`model` 和 `texture` 指定模型和贴图，`collider` 开启碰撞。

批量摆放时，用 `count` 指定数量，程序在球面上随机生成这些物体的位置。

```text
# Scatter a group of objects
<类型> count <数量> [seed <整数>] [height <h>] [scale <s>] [资源字段]
```

例如，在 Earth 上随机散布草。

```text
# File: resources/levels/solar_system.lvl

grass count 720 seed 33 scale 1.65 texture resources/textures/grass_albedo.png
```

这条记录生成 720 片草。固定 `seed 33` 后，重新加载会得到同样的布局。这批草都放大到 `1.65` 倍，并共用贴图 `grass_albedo.png`。

#### 2.1.2 生成场景

`c` 是 Earth 的球心，`R` 是它的半径。从球心沿方向 `u` 走 `R + h`，就得到离地高度为 `h` 的摆放位置。`u` 也是物体自己的向上方向。

$$
\mathbf{p}=\mathbf{c}+(R+h)\,\mathbf{u}
$$

`surfaceWorldMatrix()` 把位置、朝向和缩放合成一个矩阵。用这个矩阵乘模型顶点，就能求出该顶点在场景中的位置。

```cpp
// File: gameplay/LevelLoader.cpp | Function: LevelLoader::LevelObjectDesc::surfaceWorldMatrix

// Use the outward direction as up and place the object along it.
const Vec3 up = surfaceDir.normalize();
const Vec3 pos = center + up * (radius + height);

// Build the right and forward axes along the surface.
const Vec3 right = Cross(up, kWorldForward).normalize();
const Vec3 forward = Cross(right, up);
// Apply scale and yaw before placing the object in the scene.
return Matrix::fromBasis(right, up, forward, pos) * Matrix::rotationY(yaw) * Matrix::scaling(scale);
```

#### 2.1.3 加载资源并绘制

程序生成天体、草和天空球的网格，并从 `.gem` 文件加载树、兔子和霸王龙。网格和每个物体的摆放数据会送到 GPU。同一张贴图可以重复使用，需要碰撞的物体则会把碰撞盒交给 `GameScene`。

每帧用更新后的相机和角色姿势绘制场景。渲染器依次记录自发光物体、不透明物体、草、天空和碰撞盒的绘制命令。`finishFrame()` 将这些命令交给 GPU，并显示这一帧。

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

`GameSceneImpl::update()` 先算出玩家的新位置。霸王龙根据这个位置决定是否吼叫，相机也跟着玩家的位置和视线更新。相机矩阵存到 `viewProj_`，供这一帧绘制使用。

```cpp
// File: gameplay/GameScene.cpp | Function: GameSceneImpl::update

time_ = totalTime;
// Move the player and check for collisions.
player_.update(dt, obstacles_);
// Update each character using the player's new position.
renderer_.updateCharacters(dt, player_.eyePosition());
// Set the camera from the player's eye position, view and up direction.
camera_.setPose(player_.eyePosition(), player_.viewForward(), player_.up());
// Save the view-projection matrix for this frame.
viewProj_ = camera_.viewProjMatrix();
```

#### 2.2.1 第一人称相机与球面移动

玩家脚下的地面方向会随球面变化。沿脚下的切线走一步，玩家会比原来离球心更远，所以每步都要把位置拉回原来的球心距离。

图中，WASD 让玩家从 `p` 向切线方向走到 `q`。程序沿球心 `c` 指向 `q` 的方向取距离 `r`，得到新位置 `p′`。这样移动前后的离地高度相同。
$$
\begin{aligned}
\mathbf{q} &= \mathbf{p} + \Delta\mathbf{p} \\
r &= \lVert \mathbf{p} - \mathbf{c} \rVert \\
\mathbf{p}' &= \mathbf{c} + r\,\frac{\mathbf{q} - \mathbf{c}}{\lVert \mathbf{q} - \mathbf{c} \rVert}
\end{aligned}
$$

![Move on the surface](assets/image-20261213172432421.png)

*图 2　球面移动的切向位移与径向投影。*

`moveOnSurface()` 先算出切向位移，再用移动前到球心的距离算出新位置。

```cpp
// File: gameplay/Player.cpp | Function: Player::moveOnSurface

// Calculate the step from p to q along the tangent plane.
const Vec3 movementDir = (forward_ * forwardInput + right * rightInput).normalize();
const Vec3 movementOffset = movementDir * (walkSpeed * dt);

// Get the offset from the center c to the player p.
const Vec3 previousOffsetDir = position_ - surfaceCenter_;
// Add the step to get the offset from c to q.
const Vec3 currentOffsetDir = previousOffsetDir + movementOffset;

// Project q back to the same distance from the center to get p'.
const Vec3 nextPos = surfaceCenter_ + currentOffsetDir.normalize() * previousOffsetDir.length();
```

位置更新后，`alignTangentFrame()` 用球心指向玩家的新方向作为向上方向，再调整前进方向，让它沿着脚下的切平面。

```cpp
// File: gameplay/Player.cpp | Function: Player::alignTangentFrame

// Point up away from the planet's center.
up_ = (position_ - surfaceCenter_).normalize();      
// Keep forward and right along the tangent plane.
forward_ = (forward_ - up_ * Dot(forward_, up_)).normalize(); 
bodyRight_ = (bodyRight_ - up_ * Dot(bodyRight_, up_)).normalize();
```



#### 2.2.2 OBB 碰撞检测与响应

树、兔子和霸王龙都通过 `collider` 开启碰撞。加载模型时，程序找出各轴上最外侧的顶点，用一个盒子包住整个模型。这个盒子随物体一起旋转、移动和缩放，称为有向包围盒（OBB）。玩家每次尝试移动时，也会在目标位置建立一个盒子，盒顶朝向球心外侧。

<img src="./assets/image-20261213230734663.png" alt="T-Rex collision box" style="zoom:50%;" />

*图 3　霸王龙的碰撞盒。*

碰撞判断使用分离轴定理（SAT）。如图所示，把两个盒子各自占的范围标到同一条线上。只要找到一条线，让两个盒子占的两段分开，就能确定它们没有重叠。程序先检查两个盒子各自的长、宽、高方向，再用两组边的方向做叉乘，得到最多 9 个额外的检查方向。

![Separating axis test](assets/obb-sat-projection.png)

*图 4　两个盒子在同一条线上占的范围之间有空隙。*

`addObject()` 用物体的世界矩阵把盒子放到场景中的正确位置，并让它跟着模型转动。`GameScene` 再把它放进障碍物列表 `obstacles_`。

```cpp
// File: gameplay/SceneRenderer.cpp | Function: SceneRenderer::addObject

// Use the world matrix to position, rotate, and scale the box.
if (desc.hasCollider)
    worldBounds = Alder::OBB::fromBounds(batch->item.mesh.localBounds(), world);
```

`separates()` 检查两个盒子在当前这条线上占的范围。如果两段之间有空隙，或者只在端点相接，`overlaps()` 就返回 `false`。

```cpp
// File: src/model/OBB.cpp | Function: Alder::OBB::overlaps

const Vec3 offset = other.center - center;
const auto separates = [&](const Vec3 &axis)
{
    // Measure the distance between the box centers along this axis.
    const float distance = std::abs(Dot(offset, axis));
    // Return true if the two ranges are apart or just touch.
    return distance >= projectionRadius(axis) + other.projectionRadius(axis);
};
```

`isBlocked()` 用玩家在新位置的盒子逐个检查障碍物。走路被挡住就取消这一步。跳跃被挡住就停止上升，下落被挡住则停止下落，并将玩家标为着地。

```cpp
// File: gameplay/Player.cpp | Function: Player::isBlocked

// Build a box where the player would move.
const Alder::OBB bounds{center, {playerRadius, halfHeight, playerRadius}, {right, up, forward}};

// Return true as soon as the player box overlaps an obstacle.
for (const auto &obstacle : obstacles)
{
    if (bounds.overlaps(obstacle))
        return true;
}
return false;
```

#### 2.2.3 骨骼动画与玩家交互

霸王龙平时播放待机动画。玩家走进距离霸王龙 10 个单位以内的范围时，它吼叫一次，播完就回到待机。一直站在附近只会触发一次吼叫。

控制器比较玩家这一帧和上一帧是否在范围内，以判断玩家是否刚刚走进来。每次切换动画时，从新动画的开头播放。

```cpp
// File: gameplay/AnimatedCharacter.cpp | Function: AnimationController::update

// Return to idle when the roar ends.
if (state_ == State::Roar && time_ >= roarDuration)
{
    state_ = State::Idle;
    time_ = 0.0f;
}

// Start the roar if the dinosaur is idle and the player just entered range.
if (state_ == State::Idle && playerNear && !playerWasNear_)
{
    state_ = State::Roar;
    time_ = 0.0f;
}
playerWasNear_ = playerNear;
```

CPU 根据播放时间找到相邻的两个关键帧，让骨骼的位置、大小和朝向在两帧之间平滑变化。位置和大小用线性插值，朝向用四元数 SLERP。每根骨骼还要跟随它的父骨骼。程序最后求出蒙皮矩阵 `Mᵢ`，用它将模型顶点从原姿势带到当前姿势。

$$
\mathbf{p}_{\mathrm{skin}} = \sum_{i=1}^{4} w_i\,M_i\,\mathbf{p}
$$

`BoneIds` 记录影响顶点的四根骨骼，`BoneWeights` 记录每根骨骼的影响大小 `wᵢ`。着色器算出顶点随骨骼移动后的位置，再把它放到世界空间。

```hlsl
// File: resources/shaders/lit_animated_vs.txt | Function: VS

// Blend the four bone transforms for this vertex.
float4x4 skin = bones[input.BoneIds.x] * input.BoneWeights.x;
skin += bones[input.BoneIds.y] * input.BoneWeights.y;
skin += bones[input.BoneIds.z] * input.BoneWeights.z;
skin += bones[input.BoneIds.w] * input.BoneWeights.w;

// Apply the bone transforms, then move the vertex into world space.
const float4 worldPos = mul(world, mul(skin, float4(input.Pos, 1.0f)));
```

### 2.3 场景渲染

#### 2.3.1 纹理与光照

顶点着色器先用世界矩阵 `W` 把顶点放到场景里，再用观察矩阵 `V` 和投影矩阵 `P` 算出裁剪空间坐标。GPU 把三角形铺到屏幕上，并根据三角形的三个顶点算出每个片元的贴图坐标、世界位置和表面朝向。

$$
\mathbf{p}_{\mathrm{clip}} = P\,V\,W\,\mathbf{p}_{\mathrm{local}}
$$

像素着色器用贴图坐标 UV 读取底色。漫反射取决于表面朝向 `N` 和太阳方向 `L` 的夹角，越朝向太阳就越亮。Blinn–Phong 高光使用半程向量 `H`，它是光照方向 `L` 和指向相机的方向 `V` 之间的中间方向。

$$
\mathbf{H} = \operatorname{normalize}(\mathbf{L}+\mathbf{V})
$$

下面的代码把太阳照亮的部分、环境光和高光加在一起。Sun 自身发光，直接用贴图颜色乘材质颜色。

```hlsl
// File: resources/shaders/lit_textured_ps.txt | Function: PS

// Read the base color and apply direct and ambient light.
const float3 albedo = tex.Sample(samplerLinear, input.UV).rgb * tint.rgb;
const float3 N = normalize(input.Normal);
const float ndotl = max(dot(N, lightDir), 0.0f);
const float3 diffuse = (albedo / PI) * (lightColor * ndotl + ambient);

// Use the half vector to calculate the highlight.
const float3 V = normalize(cameraPos - input.WorldPos);
const float3 H = normalize(lightDir + V);
const float specular = specularStrength * pow(max(dot(N, H), 0.0f), specularPower) * ndotl;
return float4(diffuse + lightColor * specular, 1.0f);
```

#### 2.3.2 不透明网格

深度缓冲记录每个像素已经画到的表面的深度。新表面只有更靠近相机时，才会写下自己的颜色和深度，所以最终看到的是最近的表面。

下面的 `LESS` 表示新深度必须更小，`depthWrite` 表示通过后把新深度记下来。`Opaque` 让新表面的颜色直接覆盖原颜色。

```cpp
// File: includes/pipeline/PSOManager.h | Struct: Alder::PSOState

// Allow only closer surfaces to write their depth.
D3D12_COMPARISON_FUNC depthFunc = D3D12_COMPARISON_FUNC_LESS;
bool depthWrite = true;

// Write the surface color directly.
BlendMode blendMode = BlendMode::Opaque;
```

#### 2.3.3 实例化渲染

多棵树可以共用一套顶点和索引。渲染器把模型、材质和贴图相同的物体放进同一批，每个物体有自己的世界矩阵，所以共用网格的树仍可以放在不同的位置。

GPU 从输入槽 0 读取共享顶点，从输入槽 1 读取各物体的摆放数据。`DrawIndexedInstanced()` 接收子网格的索引数量和这批物体的数量，用一次调用画出多个物体。

```cpp
// File: src/model/Mesh.cpp | Function: Alder::Mesh::draw

// Bind the vertices and indices shared by the batch.
g_pipeline.getCommandList()->IASetVertexBuffers(0, 1, &vbView);
g_pipeline.getCommandList()->IASetIndexBuffer(&ibView);

// Draw the same submesh for all instances in the batch.
g_pipeline.getCommandList()->DrawIndexedInstanced(numMeshIndices, instanceCount, 0, 0, 0);
```

#### 2.3.4 法线贴图

月球看起来有凹凸，是因为 `moon_normal.png` 改变了每个点用来计算光照的表面朝向，球的外形仍是原来的形状。贴图的 RGB 从 `[0, 1]` 转成 `[−1, 1]`，得到方向 `nₛ`。这个方向是相对月面描述的。程序用贴着月面的两个方向 `T`、`B` 和原始法线 `N₀`，把它换成世界空间中的方向，再计算阳光照射。

$$
\begin{aligned}
\mathbf{n}_s &= 2\,\mathbf{rgb} - (1,1,1) \\
\mathbf{n}_w &= \operatorname{normalize}(n_{s,x}\mathbf{T}+n_{s,y}\mathbf{B}+n_{s,z}\mathbf{N}_0)
\end{aligned}
$$

```mermaid
flowchart LR
    A["Normal map RGB"] --> B["Tangent-space normal"]
    C["Vertex tangent and normal"] --> D["World-space TBN"]
    B --> E["World-space normal"]
    D --> E
```

GPU 算出的切线和法线可能不再垂直。下面的代码先让切线 `T` 与法线 `N₀` 垂直，再求出沿表面的另一个方向 `B`，最后算出用于光照的新方向 `N`。

```hlsl
// File: resources/shaders/lit_normal_ps.txt | Function: PS

// Rebuild the tangent and bitangent so both are perpendicular to the normal.
const float3 baseN = normalize(input.Normal);
const float3 T = normalize(input.Tangent.xyz - baseN * dot(baseN, input.Tangent.xyz));
const float3 B = cross(baseN, T) * input.Tangent.w;

// Read the normal map and turn the sampled normal into a world-space direction.
const float3 sampleN = normalTex.Sample(samplerLinear, input.UV).rgb * 2.0f - 1.0f;
const float3 N = normalize(T * sampleN.x + B * sampleN.y + baseN * sampleN.z);
```

#### 2.3.5 草的顶点着色器动画

草沿局部水平方向摆动。草根的摆动比例是 0，所以保持在原地，草尖的比例是 1，所以摆动最大。`A` 控制摆多大，`ω` 控制摆多快，`d` 是风向，`φᵢ` 让每片草的摆动错开。

$$
\Delta\mathbf{p}_{xz} = (1-v)\,A\sin(\omega t+\phi_i)\,\mathbf{d}
$$

顶点着色器先按草叶上的高度算出该点要移多远，再沿风向移动它。随后用世界矩阵把这片草放到球面上。

```hlsl
// File: resources/shaders/grass_wind_vs.txt | Function: VS

// Give the grass root zero sway.
const float height = 1.0f - input.UV.y;

// Use the phase to shift each patch's sway, then move the vertex.
const float sway = swayAmp * sin(time * swaySpeed + input.Phase);
pos.xz += windDir * (height * sway);
```

#### 2.3.6 草的 Alpha 测试

每片草用一个矩形绘制，贴图的 Alpha 表示哪些地方可见。Alpha 小于 `0.5` 的部分会被丢弃，草叶之间便能露出背景。保留的部分照常计算颜色和遮挡。

下面的 `discard` 执行丢弃。草的两面都能看到，从背面看时，着色器把法线转向另一侧。

```hlsl
// File: resources/shaders/alpha_test_ps.txt | Function: PS

const float4 albedo = tex.Sample(samplerLinear, input.UV);

// Discard fragments with alpha below 0.5.
if (albedo.a < 0.5f) discard;

// Flip the normal when viewing the back.
const float3 N = normalize(frontFace ? input.Normal : -input.Normal);
```

#### 2.3.7 天空球

星空贴图画在半径为 1 的球上。绘制时只使用相机的朝向。玩家走动时星空不会跟着平移，转动视线时则能看到天空的不同部分。

天空最后绘制。图形管线用 `z / w` 算深度，所以让 `z` 等于 `w`，就能把天空放在深度为 1 的最远处。绘制时用 `LESS_EQUAL` 并关闭深度写入，让天空只出现在场景没有覆盖的地方。

$$
z_{\mathrm{ndc}} = \frac{z_{\mathrm{clip}}}{w_{\mathrm{clip}}} = 1
$$

下面的 `xyww` 只把深度分量 `z` 换成 `w`，其余分量照常输出。

```hlsl
// File: resources/shaders/skybox_vs.txt | Function: VS

const float4 clipPos = mul(skyViewProj, float4(input.Pos, 1.0f));

// Set z to w so the sky appears at the farthest depth.
output.Pos = clipPos.xyww;
```

## 3. 性能评估



## 4. 局限性



## 5. 反思



## 6. 结论

《Solar System》用关卡数据构建球面场景，并通过 OBB 碰撞和角色动画处理玩家交互。渲染器用实例化绘制重复物体，用法线贴图、草的摆动和天空球表现星球环境。
