# 计算机图形学课程报告

## 1. 引言

这是一款用 C++ 和 Direct3D 12 开发的第一人称探索游戏，灵感来自《星际拓荒》（Outer Wilds）。玩家可以在 Earth 的球面上行走和跳跃，观察太阳、月亮和星空。

<img src="assets/image-20261213173604430.png" alt="Solar System gameplay" style="zoom:50%;" />

*图 1　游戏运行画面。*

## 2. 技术实现

游戏启动时先加载关卡。运行后，每帧更新玩家、角色和相机，再绘制这一帧的场景。

### 2.1 从关卡文件到画面

关卡文件决定场景里有哪些物体、它们摆在哪里，以及使用哪些模型和贴图。

#### 2.1.1 关卡文件

关卡中的地表物体可以单独放置，也可以批量散布。`dir` 指定从地心指向单个物体的方向。`yaw` 的单位是弧度。树、兔子和霸王龙用 `collider` 开启碰撞，省略时不参与碰撞。草不支持 `collider`。

```text
# Place one object
<类型> dir <x y z> [height <h>] [yaw <弧度>] scale <sx sy sz> [资源字段] [collider]
```

例如，在 Earth 上放置一只霸王龙。

```text
# File: resources/levels/solar_system.lvl

character dir -1 3 0 yaw -0.79 scale 0.01 0.01 0.01 model resources/models/TRex.gem texture resources/models/Textures/T-rex_Base_Color_alb.png collider
```

这条记录把霸王龙放在从球心出发的 `(-1, 3, 0)` 方向上。它绕自己的上轴转动 −0.79 弧度，整体缩小到原尺寸的 0.01 倍。`model` 和 `texture` 指定模型和贴图，`collider` 开启碰撞。

批量摆放时，`count` 指定数量。程序均匀随机选取单位方向的 Y 分量和方位角，让球面上面积相同的区域有相同的采样概率。每个物体还会随机绕自己的上轴转动。

```text
# Scatter a group of objects
<类型> count <数量> [seed <整数>] [height <h>] [scale <s>] [资源字段] [collider]
```

例如，在 Earth 上随机散布草。

```text
# File: resources/levels/solar_system.lvl

grass count 720 seed 33 scale 1.65 texture resources/textures/grass_albedo.png
```

这条记录生成 720 片草。固定 `seed 33` 后，在同一版本的程序中重新加载会得到同样的布局。这批草都放大到 `1.65` 倍，并共用贴图 `grass_albedo.png`。

#### 2.1.2 生成场景

程序先把从地心指向物体的方向归一化，得到单位向量 `u`。设地心为 `c`，地球半径为 `R`，物体离地高度为 `h`。从 `c` 沿 `u` 走 `R + h`，就得到物体原点的世界坐标 `p`。`u` 也是物体的向上方向。

$$
\mathbf{p}=\mathbf{c}+(R+h)\,\mathbf{u}
$$

`surfaceWorldMatrix()` 把位置、朝向和缩放合成一个矩阵。用这个矩阵乘模型顶点，就能求出该顶点在场景中的位置。

```cpp
// File: gameplay/LevelLoader.cpp | Function: LevelLoader::LevelObjectDesc::surfaceWorldMatrix

// Place the object along its up direction.
const Vec3 up = surfaceDir.normalize();
const Vec3 pos = center + up * (radius + height);

// Build the right and forward axes along the surface.
const Vec3 right = Cross(up, kWorldForward).normalize();
const Vec3 forward = Cross(right, up);
// Scale and turn the object, then place it on the planet.
return Matrix::fromBasis(right, up, forward, pos) * Matrix::rotationY(yaw) * Matrix::scaling(scale);
```

#### 2.1.3 加载资源并绘制

物体摆好后，渲染器要准备网格、贴图和摆放数据，供 GPU 绘制。天体、草和天空球的网格由程序生成，树、兔子和霸王龙的网格从 `.gem` 文件加载。同一张贴图可以重复使用，需要碰撞的物体还会把碰撞盒交给 `GameScene`。

渲染器每帧依次绘制太阳、不透明物体、草和天空球。`finishFrame()` 将绘制命令提交给 GPU，并显示这一帧。当前关卡使用碰撞盒做检测，正常游戏画面中不显示碰撞盒。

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

每帧分阶段更新场景。先记录当前时间并处理玩家的输入和移动，再根据玩家的新状态更新场景角色的行为和动画，最后更新相机，为这一帧的绘制准备数据。

```cpp
// File: gameplay/GameScene.cpp | Function: GameSceneImpl::update

time_ = totalTime;
// Move the player and check for collisions.
player_.update(dt, obstacles_);
// Update each character using the player's new position.
renderer_.updateCharacters(dt, player_.eyePosition());
// Set where the camera is and where it looks.
camera_.setPose(player_.eyePosition(), player_.viewForward(), player_.up());
// Save the view-projection matrix for this frame.
viewProj_ = camera_.viewProjMatrix();
```

#### 2.2.1 第一人称相机与球面移动

第一人称相机跟随玩家。玩家在球面上走动时，既要保持离地高度，也要让相机的上方向随脚下的地面变化。沿切线走一步会离球心更远，所以每步都要把位置拉回原来的球心距离。

图中，`p` 是玩家眼睛的位置。WASD 输入产生切向位移 `Δp`，得到临时位置 `q`。程序从地心 `c` 朝 `q` 移动原来的距离 `r`，得到候选位置 `p′`。这一步保持高度不变，跳跃和重力随后单独更新高度。

$$
\begin{aligned}
\mathbf{q} &= \mathbf{p} + \Delta\mathbf{p} \\
r &= \lVert \mathbf{p} - \mathbf{c} \rVert \\
\mathbf{p}' &= \mathbf{c} + r\,\frac{\mathbf{q} - \mathbf{c}}{\lVert \mathbf{q} - \mathbf{c} \rVert}
\end{aligned}
$$

![Move on the surface](assets/image-20261213172432421.png)

*图 2　球面移动的切向位移与径向投影。*

`moveOnSurface()` 算出候选位置后，只有玩家的碰撞盒与障碍物没有重叠时，才更新位置。

```cpp
// File: gameplay/Player.cpp | Function: Player::moveOnSurface

// Take a step from p to q along the tangent plane.
const Vec3 movementDir = (forward_ * forwardInput + right * rightInput).normalize();
const Vec3 movementOffset = movementDir * (walkSpeed * dt);

// Get the offset from the center c to the player p.
const Vec3 previousOffsetDir = position_ - surfaceCenter_;
// Add the step to get the offset from c to q.
const Vec3 currentOffsetDir = previousOffsetDir + movementOffset;

// Move q back to the original distance from the center.
const Vec3 nextPos = surfaceCenter_ + currentOffsetDir.normalize() * previousOffsetDir.length();
// Move only if the new position is clear.
if (!isBlocked(nextPos, obstacles))
    position_ = nextPos;
```

`alignTangentFrame()` 用地心指向玩家的方向更新 `up_`，再把行走方向 `forward_` 和碰撞盒的右方向 `bodyRight_` 调整到新的切平面上。

```cpp
// File: gameplay/Player.cpp | Function: Player::alignTangentFrame

// Point up away from the planet's center.
up_ = (position_ - surfaceCenter_).normalize();
// Keep forward and right along the tangent plane.
forward_ = (forward_ - up_ * Dot(forward_, up_)).normalize();
bodyRight_ = (bodyRight_ - up_ * Dot(bodyRight_, up_)).normalize();
```

#### 2.2.2 OBB 碰撞检测与响应

玩家每次移动前，都要判断身体在新位置会不会撞上障碍物。程序用能随物体旋转的有向包围盒（OBB）做这项检查。

加载模型时，程序找出顶点在模型空间各轴上的最小值和最大值，得到局部包围盒。`OBB::fromBounds()` 用世界矩阵变换盒子的中心和三个轴，得到世界空间中的碰撞盒。`GameScene` 将它存入 `obstacles_`。

下面是 `addObject()` 为树和兔子生成碰撞盒的代码。霸王龙在 `addCharacter()` 中用同样的方法生成一个固定的盒子。播放动画时，盒子不会跟着骨骼变形。

```cpp
// File: gameplay/SceneRenderer.cpp | Function: SceneRenderer::addObject

// Use the world matrix to move, turn, and scale the box.
if (desc.hasCollider)
    worldBounds = Alder::OBB::fromBounds(batch->item.mesh.localBounds(), world);
```

<img src="./assets/image-20261213230734663.png" alt="T-Rex collision box" style="zoom:50%;" />

*图 3　早期调试画面中的霸王龙碰撞盒。*

程序用分离轴定理（SAT）判断两个盒子是否重叠。如图 4 所示，把两个盒子各自占的范围标到同一条线上。只要两段范围分开或仅在端点相接，程序就判定没有碰撞。程序先检查两个盒子各自的三个轴，再将两组轴两两叉乘，跳过长度接近零的结果，最多再检查 9 个方向。

![Separating axis test](assets/obb-sat-projection.png)

*图 4　两个盒子在同一条线上占的范围之间有空隙。*

`separates()` 比较两个盒子的中心沿检查方向相隔多远，以及每个盒子从中心向该方向延伸多远。只要有一个方向能把盒子分开，`overlaps()` 就返回 `false`。

```cpp
// File: src/model/OBB.cpp | Function: Alder::OBB::overlaps

const Vec3 offset = other.center - center;
const auto separates = [&](const Vec3 &axis)
{
    // Measure how far apart the box centers are along this axis.
    const float distance = std::abs(Dot(offset, axis));
    // Treat gaps and touching edges as separate.
    return distance >= projectionRadius(axis) + other.projectionRadius(axis);
};
```

`isBlocked()` 在目标位置生成玩家的碰撞盒，盒子的上轴从地心指向玩家。只要与一个障碍物重叠，就取消这一步。竖直移动受阻时，`applyGravity()` 将竖直速度清零。如果玩家正在下落，还会将玩家标为着地。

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

玩家靠近霸王龙时，游戏会播放吼叫动画。CPU 根据距离选择动画并计算骨骼姿势，GPU 再按这个姿势移动模型顶点。

```mermaid
flowchart TD
    A["Eye position"] --> B["Idle or roar"]
    B --> C["Clip and play time"]
    D["Skeleton and keyframes"] --> E["CPU builds bone matrices"]
    C --> E
    E --> F["GPU moves the vertices"]
    G["Vertex bone IDs and weights"] --> F
```

**加载模型和动画。** 关卡加载 `TRex.gem` 时，`AnimatedModel` 读入网格、骨骼和动画关键帧。骨骼数据记录每根骨骼的父骨骼。每个顶点保存四个骨骼编号和对应权重，权重加起来为 1。网格先上传到 GPU，关键帧留在 CPU 上供每帧取样。

**根据玩家位置切换动作。** `AnimatedCharacter::update()` 计算玩家眼睛到霸王龙模型原点的距离。如果霸王龙正在待机，且距离刚降到 10 个单位以下，就播放吼叫动画。动画播完后回到待机，玩家留在范围内不会重复触发。

```cpp
// File: gameplay/AnimatedCharacter.cpp | Function: AnimatedCharacter::update

// Check whether the player is within range.
const bool playerNear = (playerPos - pos_).lengthSquared() < kRoarDistance * kRoarDistance;
// Pick the clip and update its play time.
animation_.update(dt, playerNear, roarDuration_);
// Use the selected clip and time to build the pose.
model_.samplePose(animation_.clip(), animation_.time());
```

**计算这一帧的骨骼姿势。** `samplePose()` 用播放时间找到当前帧和下一帧。帧号的小数部分决定两帧各占多少。到最后一帧时，程序沿用这一帧的姿势。

```cpp
// File: src/model/AnimatedModel.cpp | Function: Alder::AnimatedModel::samplePose

// Turn play time into a frame number.
const float frame = std::fmod(time * clip.ticksPerSecond, static_cast<float>(frameCount));
const auto frameIndex = static_cast<std::size_t>(frame);
// Use the fraction between frames to blend their poses.
const float blend = frame - static_cast<float>(frameIndex);
const auto nextIndex = frameIndex + 1 < frameCount ? frameIndex + 1 : frameIndex;
```

骨骼位置和缩放用线性插值，旋转用四元数 `slerp()`。程序先算父骨骼，再把父骨骼的变换乘以子骨骼的局部变换。最后，程序将每根骨骼的当前变换依次乘以逆绑定矩阵和模型的全局逆矩阵，得到蒙皮矩阵 `Mᵢ`。

```cpp
// File: src/model/AnimatedModel.cpp | Function: Alder::AnimatedModel::samplePose

// Build one skinning matrix per bone.
const Matrix globalInverse = toMatrix(animation_->globalInverse);
for (std::size_t boneIndex = 0; boneIndex < bones.size(); ++boneIndex)
{
    const Matrix inverseBind = toMatrix(bones[boneIndex].offset);
    boneMatrices_[boneIndex] =
        boneMatrices_[boneIndex] * inverseBind * globalInverse;
}
```

**用 GPU 蒙皮并绘制。** `Material::apply()` 把骨骼矩阵、角色的世界矩阵和相机的观察投影矩阵传给顶点着色器。着色器按 `BoneIds` 取出四个矩阵，再按 `BoneWeights` 加权求和。公式中，`p` 是原顶点的齐次坐标 `(x, y, z, 1)`，`Mᵢ` 和 `wᵢ` 是第 `i` 个编号对应的矩阵和权重。

$$
\mathbf{p}_{\mathrm{skin}} = \sum_{i=1}^{4} w_i\,M_i\,\mathbf{p}
$$

蒙皮后的顶点再经过世界变换和相机变换，得到裁剪空间坐标。法线也随骨骼变换，供像素着色器计算光照。

```hlsl
// File: resources/shaders/lit_animated_vs.txt | Function: VS

// Blend the four bone transforms for this vertex.
float4x4 skin = bones[input.BoneIds.x] * input.BoneWeights.x;
skin += bones[input.BoneIds.y] * input.BoneWeights.y;
skin += bones[input.BoneIds.z] * input.BoneWeights.z;
skin += bones[input.BoneIds.w] * input.BoneWeights.w;

PS_INPUT output;
// Apply the bone, world, and camera transforms in order.
const float4 worldPos = mul(world, mul(skin, float4(input.Pos, 1.0f)));
output.Pos = mul(viewProj, worldPos);
```

### 2.3 场景渲染

场景准备好后，渲染器负责算出物体在屏幕上的位置、颜色和遮挡关系。草、月球和星空各自需要不同的绘制方式。

#### 2.3.1 纹理与光照

以树和兔子为例，顶点着色器用世界矩阵 `W` 把局部顶点变换到世界空间。相机把投影矩阵 `P` 和观察矩阵 `V` 相乘，得到 `viewProj`。着色器再用它把世界坐标变换到裁剪空间。

$$
\mathbf{p}_{\mathrm{clip}} = P\,V\,W\,\mathbf{p}_{\mathrm{local}}
$$

GPU 在三角形内插值得到每个片元的贴图坐标、世界位置和法线。像素着色器用贴图坐标 UV 读取底色。漫反射取决于法线 `N` 与光照方向 `L` 的夹角。`setLighting()` 从物体原点指向太阳来计算 `L`。树、兔子和草按批次共用从地心指向太阳的方向。

Blinn–Phong 高光使用半程向量 `H`。它是 `L` 与片元指向相机的单位向量 `V` 相加后归一化的结果。

$$
\mathbf{H} = \operatorname{normalize}(\mathbf{L}+\mathbf{V})
$$

下面的代码把太阳照亮的部分、环境光和高光加在一起。Sun 自身发光，直接用贴图颜色乘材质颜色。

```hlsl
// File: resources/shaders/lit_textured_ps.txt | Function: PS

const float PI = 3.14159265f;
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

树、兔子等不透明物体会挡住彼此，程序用深度缓冲决定哪些表面能被看到。深度缓冲记录每个像素上已画表面的深度。新表面只有更靠近相机时，才会写下自己的颜色和深度，所以最终看到的是最近的表面。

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

关卡里有 28 棵树、15 只兔子和 720 片草。同类物体可以共用同一套网格，只需为每个物体保存自己的摆放数据。这样，同一个子网格可以通过一次绘制调用画出整批物体。

```mermaid
flowchart TD
    A["Level objects"] --> B["Group matching objects"]
    B --> C["Shared mesh"]
    B --> D["One transform per object"]
    C --> E["Draw indexed instances"]
    D --> E
    E --> F["Vertex shader places each copy"]
```

**将物体分批。** `findOrCreateBatch()` 按材质、模型路径和贴图路径查找已有批次。找不到时就加载网格并创建新批次。`addObject()` 将每个物体的世界矩阵加到批次里，草还会记录自己的摆动相位。

```cpp
// File: gameplay/SceneRenderer.cpp | Function: SceneRenderer::addObject

// Find or create a batch that shares the mesh and material.
InstanceBatch *batch = findOrCreateBatch(desc, material);
if (!batch)
    return false;

// Collider setup is omitted here.
// Save the world matrix and the grass sway phase.
batch->instances.push_back({world, isGrass ? nextGrassPhase_++ : 0.0f});
```

**上传每个物体的数据。** 关卡初始化时，`SceneRenderer::init()` 调用 `setInstances()`，把每批的实例数据上传到 GPU。每条记录是一个 `MeshInstance`，缓冲区的步长就是这条记录的大小。实例数量也在这里保存，供后续绘制使用。

```cpp
// File: src/model/Mesh.cpp | Function: Alder::StaticMesh::setInstances

// Send the instance records to the GPU.
g_pipeline.uploadResource(buffer.Get(), instances.data(), size,
                          D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER);

// Save the record size and instance count.
instanceView_ = {buffer->GetGPUVirtualAddress(), size, sizeof(MeshInstance)};
instanceCount_ = static_cast<unsigned int>(instances.size());
```

**绑定缓冲并提交绘制。** `bindInstances()` 把实例缓冲绑定到输入槽 1。共享的顶点缓冲放在槽 0，三角形使用的顶点编号由索引缓冲提供。GPU 读取槽 0 时按顶点推进，读取槽 1 时按实例推进。以树为例，每个子网格只提交一次绘制，实例数量是 28。

```cpp
// File: src/model/Mesh.cpp | Function: Alder::Mesh::draw

// Bind the vertices and indices shared by the batch.
g_pipeline.getCommandList()->IASetVertexBuffers(0, 1, &vbView);
g_pipeline.getCommandList()->IASetIndexBuffer(&ibView);

// Draw this submesh for every object in the batch.
g_pipeline.getCommandList()->DrawIndexedInstanced(numMeshIndices, instanceCount, 0, 0, 0);
```

**把每个实例放到场景里。** 顶点着色器从 `WORLD0` 到 `WORLD3` 取出当前实例的世界矩阵。虽然每棵树使用的局部顶点相同，乘以各自的世界矩阵后，顶点就落在不同的位置。草的顶点着色器还读取 `PHASE`，让每片草的摆动错开。

```hlsl
// File: resources/shaders/lit_instanced_vs.txt | Function: VS

// Build the world matrix for this instance.
const float4x4 world = float4x4(input.World0, input.World1, input.World2, input.World3);
// Place the shared vertex at this instance's position.
const float4 worldPos = mul(world, float4(input.Pos, 1.0f));
```

#### 2.3.4 法线贴图

月球使用 `moon_normal.png` 改变每个像素计算光照时使用的法线。图 5 中，陨石坑边缘的明暗变化让月面看起来有起伏，球体网格仍保持原来的形状。

![Moon craters lit using a normal map](assets/image-moon-normal-mapping.png)

*图 5　月球表面的法线贴图效果。*

着色器把贴图的 RGB 从 `[0, 1]` 转成 `[−1, 1]`，得到相对月面的方向 `nₛ`。再用沿月面的两个方向 `T`、`B` 和原始法线 `N₀`，将它转换为世界空间中的法线。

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

// Keep the tangent and bitangent at right angles to the normal.
const float3 baseN = normalize(input.Normal);
const float3 T = normalize(input.Tangent.xyz - baseN * dot(baseN, input.Tangent.xyz));
const float3 B = cross(baseN, T) * input.Tangent.w;

// Read the normal map and convert its normal to world space.
const float3 sampleN = normalTex.Sample(samplerLinear, input.UV).rgb * 2.0f - 1.0f;
const float3 N = normalize(T * sampleN.x + B * sampleN.y + baseN * sampleN.z);
```

#### 2.3.5 草的顶点着色器动画

草由一个矩形绘制。顶点着色器先将矩形竖起，再沿局部 XZ 平面移动顶部的两个顶点。`v` 是纹理坐标 `UV.y`，底边为 1，顶边为 0，所以 `1 - v` 让底边保持不动。`A` 表示摆幅，`ω` 控制摆动速度，`t` 是时间，`d` 是风向，`φᵢ` 让各片草的摆动错开。

$$
\Delta\mathbf{p}_{xz} = (1-v)\,A\sin(\omega t+\phi_i)\,\mathbf{d}
$$

下面的代码计算局部坐标中的偏移。着色器随后用实例的世界矩阵把草放到球面上。

```hlsl
// File: resources/shaders/grass_wind_vs.txt | Function: VS

// Stand the plane upright before applying the wind.
float3 pos = float3(input.Pos.x, 0.5f - input.Pos.z, input.Pos.y);
const float3 normal = float3(input.Normal.x, -input.Normal.z, input.Normal.y);

// Give the grass root zero sway.
const float height = 1.0f - input.UV.y;

// Give each grass patch its own sway timing.
const float sway = swayAmp * sin(time * swaySpeed + input.Phase);
pos.xz += windDir * (height * sway);
```

#### 2.3.6 草的 Alpha 测试

草叶之间应该看得见背景。每片草只用一个矩形绘制，所以程序通过贴图的 Alpha 判断矩形里哪些部分要留下。Alpha 小于 `0.5` 的部分会被丢弃，草叶之间便能露出背景。保留的部分照常计算颜色和遮挡。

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

程序把星空贴图 `skybox_stars.jpg` 绘制在半径为 1 的球上。如图 6 所示，星星和银河来自同一张贴图，太阳和月球则是单独绘制的球体。

<img src="assets/image-skybox.png" alt="Star field behind the Sun and Moon" style="zoom:50%;" />

*图 6　太阳和月球背后的星空。*

`skyViewProjMatrix()` 把视点设在原点，保留相机的朝向和投影。相机平移不会使星空产生视差。玩家沿球面行走时，视线和向上方向仍会随地面改变，看到的星空也会随之转动。

天空最后绘制。图形管线用 `z / w` 算深度，所以让 `z` 等于 `w`，就能把天空放在深度为 1 的最远处。绘制时用 `LESS_EQUAL` 并关闭深度写入，让天空只出现在场景没有覆盖的地方。

$$
z_{\mathrm{ndc}} = \frac{z_{\mathrm{clip}}}{w_{\mathrm{clip}}} = 1
$$

下面的 `xyww` 只把深度分量 `z` 换成 `w`，其余分量照常输出。

```hlsl
// File: resources/shaders/skybox_vs.txt | Function: VS

const float4 clipPos = mul(skyViewProj, float4(input.Pos, 1.0f));

// Set z to w so the sky has depth 1.
output.Pos = clipPos.xyww;
```

## 3. Performance Evaluation

I used a test build to run two scripted walks in the same level. One route crossed an open area. The other passed more objects. I ran each route three times on an RTX 5070 Ti Laptop GPU at 1024 × 768 with VSync on. Each run had a two-second warm-up and five seconds of recording.

| Route | Average FPS | Average frame time | Average GPU draw time |
|---|---:|---:|---:|
| Open area | 59.95 | 16.68 ms | 0.16 ms |
| Dense area | 59.92 | 16.69 ms | 1.08 ms |

Both routes averaged about 60 FPS with VSync on. The dense area took more GPU time per frame.

## 4. Limitations

1. **Scene lighting.** Objects can receive direct sunlight even when a planet blocks the Sun.
2. **Visibility culling.** The GPU still processes objects outside the view or behind a planet.
3. **Grass appearance.** Each patch uses one textured plane. It looks flat up close or from the side.
4. **Collision detection.** The game checks boxes one by one. A clear step requires testing every obstacle.
5. **Moon surface detail.** The craters affect lighting only. The Moon's outline stays smooth.

## 5. Reflection

If I started again, I would group scene objects by location. For collision detection, I would use an octree to find nearby obstacles and check only their collision boxes. For rendering, I would divide each planet's surface into regions and use instancing for the trees and grass in each region. The renderer could then skip whole batches outside the camera view.

I would also let players fly to other planets and explore them on foot. Each planet would orbit the Sun and spin on its own axis. The target planet's position would depend on the departure time, so players would need to adjust their flight path.

## 6. 结论

《Solar System》用关卡数据构建球面场景，并通过 OBB 碰撞和角色动画处理玩家交互。渲染器用实例化绘制重复物体，用法线贴图、草的摆动和天空球表现星球环境。
