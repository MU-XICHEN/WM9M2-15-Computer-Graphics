# `.lvl` 关卡文件格式

游戏启动时读取 `resources/levels/solar_system.lvl`。文件使用纯文本，每行写一条记录，字段用空白分隔。空行会被跳过，`#` 到行尾是注释。关键字和天体名称区分大小写，资源路径相对游戏运行目录，路径中请勿使用空格。

以下语法中，`<...>` 表示要填入的值，`[...]` 表示可省略的部分。实际文件不写这些括号。

## 关卡与天体

```text
skybox <贴图路径>
body <名称> radius <半径> position <x y z> color <r g b> texture <贴图路径> [normal <法线贴图路径>] [emissive]
```

- `skybox` 指定星空背景贴图。
- `body` 定义一个球形天体。`position` 是球心的世界坐标，`color` 是 RGB 颜色系数。`normal` 为天体指定法线贴图，`emissive` 将天体标记为自发光。当前场景用带 `emissive` 的 `Sun` 作为光源。

## 场景物体

`<类型>` 可以填 `static_mesh`（静态模型）、`grass`（草）或 `character`（动画角色）。玩家从 `Earth` 顶部出生，地表物体也放在 `Earth` 上。两者都使用 `body Earth` 记录中的球心和半径。

```text
# 放置一个物体
<类型> dir <x y z> [height <h>] [yaw <角度>] scale <sx sy sz> [资源字段]

# 随机散布一批物体
<类型> count <数量> [seed <整数>] [height <h>] [scale <s> 或 scale_range <最小值 最大值>] [资源字段]
```

- `dir` 是从球心向外的方向，程序会将其归一化并作为物体的局部上方向。`height` 是沿该方向相对球面的高度，`yaw` 是绕局部上方向旋转的弧度，二者默认都是 `0`。单个物体的 `scale` 写三个分量，资源字段放在其后。
- 批量散布时，`scale` 写一个统一缩放值，`scale_range` 为每个物体随机选取一个统一缩放值，两者均省略时使用 `1`。设置 `seed` 可以在重启后复现同一分布。

| 资源字段 | 用途 |
|---|---|
| `model <路径>` | `static_mesh` 和 `character` 的 `.gem` 模型。草使用程序生成的平面。 |
| `texture <路径>` | 草需要指定贴图。静态模型和动画角色可以用此字段覆盖 `.gem` 材质中的颜色贴图。 |
| `collider <minX minY minZ maxX maxY maxZ>` | 覆盖静态模型或动画角色的模型空间包围盒。程序用物体的世界变换构建碰撞用的 OBB。省略时使用模型自身的包围盒。 |

## 当前关卡示例

```text
skybox resources/textures/skybox_stars.jpg
body Sun radius 180 position -600 0 0 color 1 1 1 texture resources/textures/sun_albedo.jpg emissive
body Earth radius 45 position 900 0 0 color 0.55 0.40 0.28 texture resources/textures/moon_albedo.png
grass count 240 seed 33 scale_range 1.2 2.1 texture resources/textures/grass_albedo.png
```
