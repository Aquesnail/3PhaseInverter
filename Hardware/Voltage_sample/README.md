# Voltage_sample —— 两块板，两个独立 KiCad 工程

原先「隔离电压/电流采样板」和「网侧电压电流采样板」挤在同一个 `Voltage.kicad_pro` 里
（两个根图纸 + 一张 PCB），现在拆成两个工程。

> 网侧采样板已收窄为**只做电压采样**（电流采样后续拆成独立板）。

## 目录结构

```
Voltage_sample/
├─ shared/
│  └─ libs/                      两个工程共用（唯一一份）
│     ├─ JLCImport.kicad_sym     自定义符号库
│     ├─ JLCImport.pretty/       自定义封装库
│     └─ JLCImport.3dshapes/     3D 模型
├─ Voltage/                      工程 A：隔离电压/电流采样板
│  ├─ Voltage.kicad_pro / .kicad_sch / .kicad_pcb
│  ├─ ISO_Voltage_Sample.kicad_sch
│  ├─ Bias.kicad_sch
│  └─ fp-lib-table / sym-lib-table   -> ${KIPRJMOD}/../shared/libs/...
└─ Grid_Voltage_Sample/          工程 B：网侧电压采样板
   ├─ Grid_Voltage_Sample.kicad_pro / .kicad_sch / .kicad_pcb
   ├─ Sample.kicad_sch
   ├─ Bias.kicad_sch
   └─ fp-lib-table / sym-lib-table   -> ${KIPRJMOD}/../shared/libs/...
```

## 怎么打开

直接用 KiCad 打开对应的 `.kicad_pro`：

- 采样板 → `Voltage/Voltage.kicad_pro`
- 网侧电压板 → `Grid_Voltage_Sample/Grid_Voltage_Sample.kicad_pro`

**不要**把整个 `Voltage_sample` 当工程打开（它只是存放目录，没有工程文件）。

## 库：共用一份

两个工程的 `fp-lib-table` / `sym-lib-table` 都用相对路径指向 `../shared/libs/...`
（`${KIPRJMOD}/../shared/libs/...`）：

- 改 `shared/libs/JLCImport.kicad_sym` / `.pretty` → **两个工程同时生效**
- 整个 `Voltage_sample` 目录可以直接拷贝/移动，不用改路径
- 3D 模型路径也是 `${KIPRJMOD}/../shared/libs/JLCImport.3dshapes/...`

## 图纸：各自独立

`Bias.kicad_sch` 各有一份（`Voltage/`、`Grid_Voltage_Sample/`），改一边不影响另一边。

## 规则：一次性拷贝，之后各自独立

拆分时把板级设计规则、网络类、ERC 等级从 `Voltage.kicad_pro` 原样拷进 `Grid_Voltage_Sample.kicad_pro`：

| 项 | 值 |
|---|---|
| 最小线宽 | 0.127 mm |
| 最小间距 | 0.127 mm |
| 铜到板边 | 0.5 mm |
| 孔间距 / 孔到孔 | 0.25 mm |
| 网络类 | `Default`（0.127 / 0.2）、`diff`（0.2 / 0.2） |

之后两边各自独立（KiCad 本身没有跨工程共享规则的机制）。

## 需要注意

1. **`Grid_Voltage_Sample.kicad_pcb` 还没画板框**（`Edge.Cuts` 为空），
   DRC 会报一条 `invalid_outline`；当前还有大量元件未布线（unconnected）。
2. 工程改名后如果 KiCad 还开着旧路径，**先关掉再重新打开新的 `.kicad_pro`**，
   避免内存里的旧工程状态覆盖文件。
3. `Voltage.kicad_pro` 里的网络名带着 `/Voltage/` 层级前缀，和原理图里的
   `/ISO_Voltage_Sample/...` 不完全一致（schematic parity 会报 net_conflict），
   只影响名字不影响连接；有空做一次 `Tools → Update PCB from Schematic` 可规整。

## 快速自检（可选）

```powershell
$cli = 'C:\Program Files\KiCad\10.0\bin\kicad-cli.exe'
& $cli sch export netlist -o $env:TEMP\a.net --format orcadpcb2 .\Voltage\Voltage.kicad_sch
& $cli sch export netlist -o $env:TEMP\b.net --format orcadpcb2 .\Grid_Voltage_Sample\Grid_Voltage_Sample.kicad_sch
& $cli pcb drc -o $env:TEMP\a.json --format json --severity-all .\Voltage\Voltage.kicad_pcb
```
