# Voltage_sample —— 两块板，两个独立 KiCad 工程

原先「电压/电流采样板」和「网侧电压电流采样板」挤在同一个 `Voltage.kicad_pro` 里
（两个根图纸 + 一张 PCB），现在拆成两个工程：库共用一份，图纸各自独立，规则一次性拷好。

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
└─ Grid_VI_Sample/               工程 B：网侧电压电流采样板（新，PCB 还是空的）
   ├─ Grid_VI_Sample.kicad_pro / .kicad_sch / .kicad_pcb
   ├─ Sample.kicad_sch
   ├─ Bias.kicad_sch
   └─ fp-lib-table / sym-lib-table   -> ${KIPRJMOD}/../shared/libs/...
```

## 怎么打开

直接用 KiCad 打开对应的 `.kicad_pro`：

- 采样板 → `Voltage/Voltage.kicad_pro`
- 网侧采样板 → `Grid_VI_Sample/Grid_VI_Sample.kicad_pro`

**不要**把整个 `Voltage_sample` 当工程打开（它只是存放目录，没有工程文件）。

## 库：共用一份

两个工程的 `fp-lib-table` / `sym-lib-table` 都用相对路径指向 `../shared/libs/...`
（`${KIPRJMOD}/../shared/libs/...`）：

- 改 `shared/libs/JLCImport.kicad_sym` / `.pretty` → **两个工程同时生效**
- 整个 `Voltage_sample` 目录可以直接拷贝/移动，不用改路径
- 3D 模型路径也是 `${KIPRJMOD}/../shared/libs/JLCImport.3dshapes/...`

> 已去掉 `sym-lib-table` 里指向 `C:\Users\...\Documents\temp\New_Library_0.kicad_sym`
> 的外部绝对路径（工程里没有符号用到它）。

## 图纸：各自独立

`Bias.kicad_sch` 已经**各复制一份**（`Voltage/Bias.kicad_sch`、`Grid_VI_Sample/Bias.kicad_sch`），
改一边不影响另一边。其余图纸本来就只属于各自的工程。

## 规则：一次性拷贝，之后各自独立

拆分时把板级设计规则、网络类、ERC 等级从 `Voltage.kicad_pro` **原样拷进** `Grid_VI_Sample.kicad_pro`：

| 项 | 值 |
|---|---|
| 最小线宽 | 0.127 mm |
| 最小间距 | 0.127 mm |
| 铜到板边 | 0.5 mm |
| 孔间距 / 孔到孔 | 0.25 mm |
| 网络类 | `Default`（0.127 / 0.2）、`diff`（0.2 / 0.2） |

之后两边各自独立（KiCad 本身没有跨工程共享规则的机制，这里就是一次拷贝）。

## 需要注意

1. **`Grid_VI_Sample.kicad_pcb` 目前是空板**（只有叠层和 setup，没有板框），
   DRC 会报一条 `Board has malformed outline`，画完板框即消失。
2. **网侧工程有重复位号**：`Sample.kicad_sch` 被实例化 3 次（Sample2/3/4），
   里面的元件还没分标注（R64 ×4、R65 ×4、U9 ×2 …共 15 组）。
   出 PCB 前先在 Eeschema 跑一次 `Tools → Annotate Schematic`。
3. `Grid_VI_Sample.kicad_sch` 里保存的符号实例数据还带着旧工程名（`Voltage`），
   第一次在 KiCad 里保存这个工程时会自动补上 `Grid_VI_Sample` 的实例记录，属正常。

## 快速自检（可选）

```powershell
$cli = 'C:\Program Files\KiCad\10.0\bin\kicad-cli.exe'
& $cli sch export netlist -o $env:TEMP\a.net --format orcadpcb2 .\Voltage\Voltage.kicad_sch
& $cli sch export netlist -o $env:TEMP\b.net --format orcadpcb2 .\Grid_VI_Sample\Grid_VI_Sample.kicad_sch
& $cli pcb drc -o $env:TEMP\a.json --format json --severity-all .\Voltage\Voltage.kicad_pcb
```
