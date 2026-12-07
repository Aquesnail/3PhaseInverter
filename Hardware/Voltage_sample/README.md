# Voltage_sample —— 两块板，两个独立 KiCad 工程

原先把「电压/电流采样板」和「半桥驱动板」挤在同一个 `Voltage.kicad_pro` 里（两个根图纸 + 一张 PCB），
现在拆成两个工程，库共用，规则在这张表里一次性拷好、之后各自独立。

## 目录结构

```
Voltage_sample/
├─ shared/                       两个工程共用（唯一一份）
│  ├─ libs/
│  │  ├─ JLCImport.kicad_sym     自定义符号库
│  │  ├─ JLCImport.pretty/       自定义封装库
│  │  └─ JLCImport.3dshapes/     3D 模型
│  └─ sheets/
│     └─ Bias.kicad_sch          偏置电路图纸（两个工程都引用这一份）
├─ Voltage/                      工程 A：电压/电流采样板
│  ├─ Voltage.kicad_pro / .kicad_sch / .kicad_pcb
│  ├─ ISO_Voltage_Sample.kicad_sch
│  └─ fp-lib-table / sym-lib-table   -> ${KIPRJMOD}/../shared/libs/...
└─ HalfBridge/                   工程 B：半桥驱动板（新，PCB 还是空的）
   ├─ HalfBridge.kicad_pro / .kicad_sch / .kicad_pcb
   ├─ Sample.kicad_sch
   └─ fp-lib-table / sym-lib-table   -> ${KIPRJMOD}/../shared/libs/...
```

## 怎么打开

直接用 KiCad 打开对应的 `.kicad_pro`：

- 采样板 → `Voltage/Voltage.kicad_pro`
- 半桥板 → `HalfBridge/HalfBridge.kicad_pro`

**不要**把整个 `Voltage_sample` 当工程打开（它只是存放目录，没有工程文件）。

## 库：共用一份

两个工程的 `fp-lib-table` / `sym-lib-table` 都用相对路径指向 `../shared/libs/...`
（`${KIPRJMOD}/../shared/libs/...`），所以：

- 改 `shared/libs/JLCImport.kicad_sym` / `.pretty` → **两个工程同时生效**
- 整个 `Voltage_sample` 目录可以直接拷贝/移动，不用改路径
- 3D 模型路径也一起改成了 `${KIPRJMOD}/../shared/libs/JLCImport.3dshapes/...`

> 已顺手去掉 `sym-lib-table` 里指向 `C:\Users\...\Documents\temp\New_Library_0.kicad_sym`
> 的那条外部绝对路径（工程里没有任何符号用到它）。

## 规则：一次性拷贝，之后各自独立

拆分时把板级设计规则、网络类、ERC 等级从 `Voltage.kicad_pro` **原样拷进** `HalfBridge.kicad_pro`：

| 项 | 值 |
|---|---|
| 最小线宽 | 0.127 mm |
| 最小间距 | 0.127 mm |
| 铜到板边 | 0.5 mm |
| 孔间距 / 孔到孔 | 0.25 mm |
| 网络类 | `Default`（0.127 / 0.2）、`diff`（0.2 / 0.2） |

**之后两边各自独立**：改 `HalfBridge` 的规则不会影响 `Voltage`，反之亦然。
（KiCad 本身不支持跨工程的规则文件，这里就是一次拷贝。）

## 需要注意的三点

1. **`Bias.kicad_sch` 是共享的**：两个工程都引用 `../shared/sheets/Bias.kicad_sch`。
   如果希望两块板各留一份、以后各自修改，告诉我，我把它复制进两个工程目录并改成相对引用。
2. **`HalfBridge.kicad_pcb` 目前是空板**（只有叠层和 setup，没有板框），
   所以 DRC 会报一条 `Board has malformed outline`。画完板框就消失。
3. **半桥工程有重复位号**：`Sample.kicad_sch` 被实例化了 3 次（Sample2/3/4），
   里面的元件还没分标注（R64 ×4、R65 ×4、U9 ×2 …共 15 组重复）。
   出 PCB 前先在 Eeschema 里跑一次 `Tools → Annotate Schematic`。

## 快速自检（可选）

```powershell
$cli = 'C:\Program Files\KiCad\10.0\bin\kicad-cli.exe'
& $cli sch export netlist -o $env:TEMP\a.net --format orcadpcb2 .\Voltage\Voltage.kicad_sch
& $cli sch export netlist -o $env:TEMP\b.net --format orcadpcb2 .\HalfBridge\HalfBridge.kicad_sch
& $cli pcb drc -o $env:TEMP\a.json --format json --severity-all .\Voltage\Voltage.kicad_pcb
```
