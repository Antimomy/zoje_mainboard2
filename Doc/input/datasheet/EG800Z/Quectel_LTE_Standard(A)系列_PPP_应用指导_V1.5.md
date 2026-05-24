# LTE Standard(A)系列

# PPP 应用指导

LTE Standard 模块系列

版本：1.5

日期：2023-09-25

状态：受控文件

上海移远通信技术股份有限公司（以下简称“移远通信”）始终以为客户提供最及时、最全面的服务为宗旨。如需任何帮助，请随时联系我司上海总部，联系方式如下：

上海移远通信技术股份有限公司

上海市闵行区田林路 1016 号科技绿洲3 期（B区）5 号楼 邮编：200233

电话： $+ 8 6$ 21 5108 6236 邮箱：info@quectel.com

或联系我司当地办事处，详情请登录：http://www.quectel.com/cn/support/sales.htm。

如需技术支持或反馈我司技术文档中的问题，请随时登录网址：

http://www.quectel.com/cn/support/technical.htm 或发送邮件至：support@quectel.com。

# 前言

移远通信提供该文档内容以支持客户的产品设计。客户须按照文档中提供的规范、参数来设计产品。同时，您理解并同意，移远通信提供的参考设计仅作为示例。您同意在设计您目标产品时使用您独立的分析、评估和判断。在使用本文档所指导的任何硬软件或服务之前，请仔细阅读本声明。您在此承认并同意，尽管移远通信采取了商业范围内的合理努力来提供尽可能好的体验，但本文档和其所涉及服务是在“可用”基础上提供给您的。移远通信可在未事先通知的情况下，自行决定随时增加、修改或重述本文档。

# 使用和披露限制

# 许可协议

除非移远通信特别授权，否则我司所提供硬软件、材料和文档的接收方须对接收的内容保密，不得将其用于除本项目的实施与开展以外的任何其他目的。

# 版权声明

移远通信产品和本协议项下的第三方产品可能包含受移远通信或第三方材料、硬软件和文档版权保护的相关资料。除非事先得到书面同意，否则您不得获取、使用、向第三方披露我司所提供的文档和信息，或对此类受版权保护的资料进行复制、转载、抄袭、出版、展示、翻译、分发、合并、修改，或创造其衍生作品。移远通信或第三方对受版权保护的资料拥有专有权，不授予或转让任何专利、版权、商标或服务商标权的许可。为避免歧义，除了正常的非独家、免版税的产品使用许可，任何形式的购买都不可被视为授予许可。对于任何违反保密义务、未经授权使用或以其他非法形式恶意使用所述文档和信息的违法侵权行为，移远通信有权追究法律责任。

# 商标

除另行规定，本文档中的任何内容均不授予在广告、宣传或其他方面使用移远通信或第三方的任何商标、商号及名称，或其缩略语，或其仿冒品的权利。

# 第三方权利

您理解本文档可能涉及一个或多个属于第三方的硬软件和文档（“第三方材料”）。您对此类第三方材料的使用应受本文档的所有限制和义务约束。

移远通信针对第三方材料不做任何明示或暗示的保证或陈述，包括但不限于任何暗示或法定的适销性或特定用途的适用性、平静受益权、系统集成、信息准确性以及与许可技术或被许可人使用许可技术相关的不侵犯任何第三方知识产权的保证。本协议中的任何内容都不构成移远通信对任何移远通信产品或任何其他硬软件、设备、工具、信息或产品的开发、增强、修改、分销、营销、销售、提供销售或以其他方式维持生产的陈述或保证。此外，移远通信免除因交易过程、使用或贸易而产生的任何和所有保证。

# 隐私声明

为实现移远通信产品功能，特定设备数据将会上传至移远通信或第三方服务器（包括运营商、芯片供应商或您指定的服务器）。移远通信严格遵守相关法律法规，仅为实现产品功能之目的或在适用法律允许的情况下保留、使用、披露或以其他方式处理相关数据。当您与第三方进行数据交互前，请自行了解其隐私保护和数据安全政策。

# 免责声明

1) 移远通信不承担任何因未能遵守有关操作或设计规范而造成损害的责任。

2) 移远通信不承担因本文档中的任何因不准确、遗漏、或使用本文档中的信息而产生的任何责任。

3) 移远通信尽力确保开发中功能的完整性、准确性、及时性，但不排除上述功能错误或遗漏的可能。除非另有协议规定，否则移远通信对开发中功能的使用不做任何暗示或法定的保证。在适用法律允许的最大范围内，移远通信不对任何因使用开发中功能而遭受的损害承担责任，无论此类损害是否可以预见。

4) 移远通信对第三方网站及第三方资源的信息、内容、广告、商业报价、产品、服务和材料的可访问性、安全性、准确性、可用性、合法性和完整性不承担任何法律责任。

版权所有 $\circledcirc$ 上海移远通信技术股份有限公司 2023，保留一切权利。

Copyright $\circledcirc$ Quectel Wireless Solutions Co., Ltd. 2023. 

# 文档历史


修订记录


<table><tr><td>版本</td><td>日期</td><td>作者</td><td>变更表述</td></tr><tr><td>1.0</td><td>2020-07-31</td><td>Chaim QIAN</td><td>初始版本</td></tr><tr><td>1.1</td><td>2021-04-02</td><td>Chaim QIAN</td><td>1.新增适用模块EC200N-CN、EC600S-CN和EC600N-CN。2.修改ATO返回值为CONNECT(第4.1.2.1章)。</td></tr><tr><td>1.2</td><td>2022-02-25</td><td>Chaim QIAN</td><td>更新适用模块:新增EC200A系列、EC800N-CN和EG915N-EU。删除EG912Y-CN。</td></tr><tr><td>1.3</td><td>2022-09-22</td><td>Chaim QIAN</td><td>更新适用模块:新增EC200M-CN、EC600M-CN、EC800M-CN和EG912N-EN。更新EG915N-EU为EG915N系列。删除EC200T系列。</td></tr><tr><td>1.4</td><td>2023-05-16</td><td>Chaim QIAN</td><td>1.更新适用模块:新增EG810M-CN和EG950A系列。删除EC600S-CN。2.更新PPP设置流程图中的模块示意图(第3.1章)。</td></tr><tr><td>1.5</td><td>2023-09-25</td><td>Chaim QIAN</td><td>1.更新适用模块:新增EC600K-CN、EC800K系列和EG800K系列。更新EC200N-CN为EC200N系列。更新EG810M-CN为EG810M系列。新增不同Flash大小的模块型号对PPP功能支持情况有所不同的备注(第1.1章)。删除模块注册CDMA网络备注(第3.2章)。</td></tr></table>

# 目录

文档历史 ..... 3

目录 ..... ... 4

表格索引..

图片索引 ..... 6

1 引言 ....

1.1. 适用模块.. .. 7

2 PPP 应用模式... 9

3 PPP 设置.. . 10

3.1. PPP 设置流程.. 1 0

3.2. PPP 设置流程建议 . .11

4 PPP 连接模式.. . 13

4.1. 数据模式和命令模式. 13

4.1.1. 从数据模式切换到命令模式. 13

4.1.1.1. 更改DTR电平切换为命令模式. . 13

4.1.1.2. 使用 ${ \mathrel { + { + } } } { \mathrel { - { } } }$ 切换至命令模式 . 13

4.1.2. 从命令模式切换到数据模式. 14

4.1.2.1. 使用ATO切换到数据模式. . 14

4.2. 数据模式下处理 URC . 14

4.3. 数据载波检测（DCD）模式. 14

5 终止 PPP 连接... . 15

6 PPP 拨号操作... . 16

6.1. 准备工作.. 16

6.2. Windows 10 系统下的 PPP 拨号.. 16

6.2.1. 调制解调器配置. 16

6.2.1.1. 添加新的调制解调器. . 16

6.2.1.2. 配置调制解调器驱动. . 20

6.2.2. 拨号上网网络配置 22

6.2.2.1. 创建新的网络连接 . 22

6.2.2.2. 配置连接. . 24

6.2.2.3. 配置拨号工具. . 25

6.2.2.4. 建立拨号上网连接 . 26

7 附录 参考文档及术语缩写.. 27

# 表格索引

表 1：适用模块.

表 2：参考文档. . 27

表 3：术语缩写. . 27

# 图片索引

图 1：PPP应用模式. 9

图 2：PPP设置流程. . 10

图 3：PPP设置推荐流程图. .11

图 4：查找电话和调制解调器. . 17

图 5：添加新的调制解调器. . 18

图 6：选择调制解调器类型. . 19

图 7：选择端口. . 19

图 8：安装新调制解调器成功.. . 20

图 9：配置调制解调器驱动. . 21

图 10：设置新的连接或网络.. . 22

图 11：设置新连接.. . 23

图 12：配置连接. . 24

图 13：配置拨号上网工具. . 25

图 14：正在连接到拨号连接. . 26

图 15：拨号连接成功. . 26

# 1 引言

本文档介绍了移远通信LTE Standard(A)系列模块的PPP功能，包括PPP应用模式、设置步骤、连接模式、终止步骤和拨号示例等。

# 1.1. 适用模块


表 1：适用模块


<table><tr><td>模块系列</td><td>模块</td></tr><tr><td rowspan="14">LTE Standard(A)</td><td>EC200A 系列</td></tr><tr><td>EC200M-CN</td></tr><tr><td>EC200N 系列</td></tr><tr><td>EC200S 系列</td></tr><tr><td>EC600K-CN</td></tr><tr><td>EC600M-CN</td></tr><tr><td>EC600N-CN</td></tr><tr><td>EC800K 系列</td></tr><tr><td>EC800M-CN</td></tr><tr><td>EC800N-CN</td></tr><tr><td>EG800K 系列</td></tr><tr><td>EG810M 系列</td></tr><tr><td>EG912N-EN</td></tr><tr><td>EG912Y-EU</td></tr></table>

EG915N 系列

EG950A 系列

# 备注

受限于模块 Flash 存储空间大小，不同型号的模块对于 PPP 功能支持有所差异，详情请咨询移远通信技术支持。

# 2 PPP 应用模式

PPP（点对点协议）的使用方法如下图所示，UART 端口或 USB 端口均可用于 PPP 连接。模块为应用程序提供 PPP 服务器，应用程序端为模块提供 PPP 客户端。同时，应用程序端必须提供 TCP/IP、HTTP(S)等协议。当建立PPP连接时，来自应用程序端的 IP报文数据流将通过模块传输到网络。

大多数标准操作系统（例如 Windows 系统、Unix/Linux 系统）都有 PPP 协议栈。针对无可用应用程序进行PPP 连接的操作系统，需先开发适用的应用软件。

![image](https://cdn-mineru.openxlab.org.cn/result/2026-05-07/ddc46009-c76f-41b2-96e4-f27dbef864f4/d73b5139c29634e51d67345ab838324c2d15a93c74fb2d86fc063eeb78555aaa.jpg)



图 1：PPP 应用模式


# 3 PPP 设置

# 3.1. PPP 设置流程

模块注册网络后，需通过 AT+CGDCONT 为 PPP 设置 APN，并通过 ATD*99#启动 PPP。执行ATD*99#后，模块将进入 PPP 帧交互流程，该流程基于标准 PPP 进行。模块数据包交互说明如下图所示。如需获取有关标准PPP 的详细信息，可参考RFC 1661。

![image](https://cdn-mineru.openxlab.org.cn/result/2026-05-07/ddc46009-c76f-41b2-96e4-f27dbef864f4/93ed6bf9816405e5ced23bfa8512bc10683cafc979c4cbe1e293170ffde63246.jpg)



图 2：PPP设置流程


# 3.2. PPP 设置流程建议

![image](https://cdn-mineru.openxlab.org.cn/result/2026-05-07/ddc46009-c76f-41b2-96e4-f27dbef864f4/2ce02b7573273ecb19486367e0a7db6479b692ca881ed6f623d22fbfa9df5396.jpg)



图3：PPP设置推荐流程图


模块上电时，如果使用主串口，通过执行 $A T + 1 P R = x x x ; 8 W$ 设置波特率。执行 ATD*99#设置 PPP 之前，必须通过 AT+CPIN?检查(U)SIM 卡的状态。当(U)SIM 卡准备就绪时，请通过 AT+CREG?和AT+CGREG?定期检查网络注册状态，直到网络准备就绪。

# 备注

1. 重启模块后，请确保 MCU 和模块同步成功。MCU 每隔 100 毫秒会向模块发送 AT<CR><LF>直至收到模块上报的OK。如果使用主串口，MCU 会在成功同步波特率后通过执行 AT+IPR=xxx;&W 来设置并保存波特率。

2. 输入下一个 AT 命令之前，MCU 需等待前一个 AT 命令的响应（如响应 OK，CME error，CMS error）。若60秒内无响应，可重启模块。

3. 强烈建议不要频繁开启或关闭模块。如果连续 3 次拨号重试失败，则可立即进行第 1 次关闭或打开（重置）模块。重置后，若拨号重试仍失败，则需等待 10 分钟后进行第 2 次重置模块，30 分钟后进行第3次重置模块，一小时后进行第4 次重置模块。

4. 如果在建立PPP 连接后 MCU 未能将数据传输到网络，请检查PPP的配置和网络状态并重启模块。

# 4 PPP 连接模式

# 4.1. 数据模式和命令模式

模块通过USB/UART端口与应用程序进行信息通信（含AT命令和数据信息）。USB/UART 端口有两种工作模式：数据模式和命令模式。

在建立PPP之前，端口处于命令模式，模块可在该状态下执行AT命令。当PPP协商开始时，端口将进入数据模式，并在建立 PPP 连接时保持为数据模式；若未成功建立 PPP 连接，端口将处于命令模式。在数据模式下，模块无法执行AT 命令。

LTE Standard(A)系列模块均提供了在数据模式与命令模式之间切换的便捷方法。

# 4.1.1. 从数据模式切换到命令模式

# 4.1.1.1. 更改 DTR 电平切换为命令模式

当已建立PPP连接且USB/UART端口处于数据模式时，将DTR电平从低电平变为高电平即可从数据模式切换至命令模式（需先执行AT&D1）。切换成功后，模块将返回 OK。

# 4.1.1.2. 使用 $\hbar \mathrm { \Phi } + \mathrm { \Phi }$ 切换至命令模式

在PPP连接成功建立后使用 $\hbar \mathrm { \neq \pm }$ ，也可将USB/UART端口从数据模式切换至命令模式。为防止 $\pm \mathbf { \nabla } \mathbf { + }$ 转义序列被误解为数据，应遵循以下要求：

1) 输入 $^ { + + + }$ 前至少一秒内不可输入任何字符。

2) 1 秒内输入 $^ { + + + }$ ，在此期间不可输入任何其他字符。

3) 输入 $^ { + + + }$ 后 1 秒内不可输入任何字符。

当接收到 $\hbar \mathrm { \neq \pm }$ 时，USB/UART端口将从数据模式切换到命令模式，模块将返回OK。

# 备注

请在完成PPP协商后执行上述操作，否则上述操作将终止 PPP 协商并且USB/UART 端口将退出数据模式。完成 PPP 协商后，当 USB/UART 端口切换到命令模式时，输入的数据被当成 AT 指令，模块保持PPP 连接状态。

# 4.1.2. 从命令模式切换到数据模式

# 4.1.2.1. 使用 ATO 切换到数据模式

当保持PPP 连接状态时，USB/UART端口处于命令模式，执行命令ATO后，即可进入数据模式。

# 举例

//当保持PPP 连接状态时，USB/UART 端口处于命令模式。

ATO 

CONNECT //表示TA已进入数据模式，从USB/UART端口输入的所有数据将被视为 PPP帧。

# 4.2. 数据模式下处理 URC

处于 PPP 连接状态下，数据模式下的来电和短信 URC 不会上报至 PPP 拨号端口，但模块的 RI 引脚电平将从高电平变为低电平并持续 120毫秒作为来电和短信URC 上报的指示。MCU 可以根据RI引脚状态将端口切换至命令模式以处理来电或短信。切换到命令模式后，如果仍然有来电或短信，将向PPP拨号端口上报 URC。

# 4.3. 数据载波检测（DCD）模式

DCD模式由AT&C决定。如果执行AT&C0，DCD引脚将不用于指示数据载波状态。而执行AT&C1，DCD 引脚将用于指示数据载波状态。当有数据载波或开始 PPP 协商时，DCD 引脚将保持低电平状态，反之则保持高电平状态。

# 备注

将模块的USB/UART端口从数据模式切换到命令模式（使用 $\hbar \mathrm { \neq \pm }$ ）时，DCD状态保持不变。

# 5 终止 PPP 连接

终止PPP拨号连接有如下两种方式：

1. 通过 LCP Terminate-Request 消息终止 PPP 连接。推荐使用该方法终止 PPP 连接。

2. TA 也可通过更改 DTR 电平终止 PPP 连接。可先通过 AT&D2 设置 DTR 功能，将 DTR 电平从低电平更改为高电平，数据连接将自动终止。PPP 连接完全终止后，USB/UART 端口将进入命令模式。举例如下：

//USB/UART 端口处于命令模式。

AT&D2 

OK 

# 备注

1. PPP终止流程须在数据模式下进行操作。

2. PPP终止流程可在PPP设置阶段或连接过程中随时进行。

# 6 PPP 拨号操作

本章节将分别介绍如何在 Windows 10 系统中建立 PPP 连接。有关 Linux 端的详细操作，请参考文档[1]。

# 6.1. 准备工作

在Windows 系统中建立PPP拨号连接之前，必须完成以下步骤：

1. 如果(U)SIM卡 PIN 已锁定，请将模块连接到PC 并输入PIN码。

2. 确保(U)SIM 卡能够成功注册 GPRS 网络。

# 6.2. Windows 10 系统下的 PPP 拨号

# 6.2.1. 调制解调器配置

# 6.2.1.1. 添加新的调制解调器

如果没有安装“标准19200 bps调制解调器”，则需要在控制面板的调制解调器中添加新的标准调制解调器。

步骤一：在主界面搜索“电话”，当出现“电话和调制解调器”时，点击进入，如下图所示。

# 最佳匹配

![image](https://cdn-mineru.openxlab.org.cn/result/2026-05-07/ddc46009-c76f-41b2-96e4-f27dbef864f4/2ec65acb491e963ba9e83f029bc85b3e61376c0ea91f4c9fbf61b84caa1b7d32.jpg)


# 电话和调制解调器

控制面板

# 搜索网页

![image](https://cdn-mineru.openxlab.org.cn/result/2026-05-07/ddc46009-c76f-41b2-96e4-f27dbef864f4/e6b3922e3f5dca2df548385d6ceb602cf8b77cf48b3e7db6867f33fbb9773316.jpg)


电话-查看网络搜索结果

![image](https://cdn-mineru.openxlab.org.cn/result/2026-05-07/ddc46009-c76f-41b2-96e4-f27dbef864f4/4cc7213ccf78911be5a1ab606311ec3d267b3f859020bae6493e61ea00058ed5.jpg)


# 电话和调制解调器

控制面板

![image](https://cdn-mineru.openxlab.org.cn/result/2026-05-07/ddc46009-c76f-41b2-96e4-f27dbef864f4/3e63b9ce484e557c272ad01238e29b0c4d74b02dd9d5bcd76d56bec6ac7de4c2.jpg)


打开

![image](https://cdn-mineru.openxlab.org.cn/result/2026-05-07/ddc46009-c76f-41b2-96e4-f27dbef864f4/7c5d6f31853a68bc3218acc3fdbb8de70b9bc22664410735b04dfab8b07b6294.jpg)


电话和调制解调器


图4：查找电话和调制解调器


步骤二：双击“电话和调制解调器”选项，选择“调制解调器” “添加(D)…”，添加新的调制解调器，如下图所示。

![image](https://cdn-mineru.openxlab.org.cn/result/2026-05-07/ddc46009-c76f-41b2-96e4-f27dbef864f4/617e30733c89ff143e4dfc116b256738abf6f7b6ccdd858b2c294818072746f6.jpg)



图 5：添加新的调制解调器


步骤三：按照屏幕所示说明安装新的调制解调器：选择“标准 19200 bps调制解调器”并选定将要安装的端口（如“COM10”）；单击“下一步(N)”按钮，直到配置完成。有关详细信息，可参考下图。

![image](https://cdn-mineru.openxlab.org.cn/result/2026-05-07/ddc46009-c76f-41b2-96e4-f27dbef864f4/6f230769ed811530ee16ad57c721be54e873cd02b4ea05377b6788360576dfde.jpg)



图 6：选择调制解调器类型


![image](https://cdn-mineru.openxlab.org.cn/result/2026-05-07/ddc46009-c76f-41b2-96e4-f27dbef864f4/52e80f790055a3a2b471309154beb4af910f2f26e48efb0142b59fa0b38b2de5.jpg)



图7：选择端口


![image](https://cdn-mineru.openxlab.org.cn/result/2026-05-07/ddc46009-c76f-41b2-96e4-f27dbef864f4/f429295c60e241804e6a410f529944af4794f764553af4db8dc4d0428a53abe2.jpg)


![image](https://cdn-mineru.openxlab.org.cn/result/2026-05-07/ddc46009-c76f-41b2-96e4-f27dbef864f4/e0ee3efbe37c5667d290bdb8043621bda373d08087704d834bbcea0ae955d0bc.jpg)



图8：安装新调制解调器成功


# 6.2.1.2. 配置调制解调器驱动

选择已安装的“标准19200 bps调制解调器”，单击“属性(P)”按钮。进入界面后，选择“调制解调器”项，将“最大端口速度(M)”修改为“115200”（默认值）。单击“高级”项，配置“额外设置”，输入 AT+CGDCONT=1,"IP","CMNET"。如下图所示。

![image](https://cdn-mineru.openxlab.org.cn/result/2026-05-07/ddc46009-c76f-41b2-96e4-f27dbef864f4/c611a5bffb2e46e1c7ee11470dab6b068cd3d349c3c59726572492d1839d5ed2.jpg)



图 9：配置调制解调器驱动


# 备注

上述示例中，AT+CGDCONT $\mathop { \cdot } \mathop { = } 1$ ,"IP","CMNET"预定义了 PDP 上下文，其中 CID 为 1，PDP 类型为 IP，APN为CMNET。CMNET 为网络运营商中国移动的APN，该APN 应替换为网络运营商定义的值。

# 6.2.2. 拨号上网网络配置

# 6.2.2.1. 创建新的网络连接

步骤一：打开“控制面板”并点击“网络和 Internet”，点击“网络和共享中心”，最后点击“设置新的连接或网络”，如下图所示。

![image](https://cdn-mineru.openxlab.org.cn/result/2026-05-07/ddc46009-c76f-41b2-96e4-f27dbef864f4/52f5bfea3f3a7b96f2433cef057a161efc07dfd1bb9eeb2a271b7440dbda1dcb.jpg)



图 10：设置新的连接或网络


步骤二：选择“连接到 Internet”，点击“下一步(N)”；点击“设置新连接(S)”后点击“拨号(D)”进行连接，如下图所示。

![image](https://cdn-mineru.openxlab.org.cn/result/2026-05-07/ddc46009-c76f-41b2-96e4-f27dbef864f4/4c3997410148071361cb5d3066cb899d8062bd10fc1f3dff8cba03f2f9ebdcd2.jpg)



图11：设置新连接


# 6.2.2.2. 配置连接

在“拨打电话号码(D)”中输入字符（例如*99#），并点击“连接(C)”，如下图所示。

![image](https://cdn-mineru.openxlab.org.cn/result/2026-05-07/ddc46009-c76f-41b2-96e4-f27dbef864f4/b949a4f49ce6b4d04e7f8bfbf18677e61940d2a67606c1deb9c1441ba4dd35a6.jpg)


![image](https://cdn-mineru.openxlab.org.cn/result/2026-05-07/ddc46009-c76f-41b2-96e4-f27dbef864f4/7651e793a84d56936b4a2a9c9ec9e4dd308351b747ea7b4939ad817942f3f844.jpg)


连接到 Internet

![image](https://cdn-mineru.openxlab.org.cn/result/2026-05-07/ddc46009-c76f-41b2-96e4-f27dbef864f4/830738999a1f9613579ab88eae3b149459e88d934afb7a348d04687d64592793.jpg)


![image](https://cdn-mineru.openxlab.org.cn/result/2026-05-07/ddc46009-c76f-41b2-96e4-f27dbef864f4/154941d0b15fdad768dd7f3be0b4d39d8e0e74c351d549949df97feccc461850.jpg)


![image](https://cdn-mineru.openxlab.org.cn/result/2026-05-07/ddc46009-c76f-41b2-96e4-f27dbef864f4/a3a537d380fe786f52a3249a63fb1f96778b94deb5f4cbd6a1ba5787cf037f7c.jpg)


![image](https://cdn-mineru.openxlab.org.cn/result/2026-05-07/ddc46009-c76f-41b2-96e4-f27dbef864f4/f72689aad71b0326861ad0c4a1fec06c85920cf79292543e5c88699ebc0dae97.jpg)


![image](https://cdn-mineru.openxlab.org.cn/result/2026-05-07/ddc46009-c76f-41b2-96e4-f27dbef864f4/8cbe2f186ad5ecb8380e163a55c8ccb32770e63cb7b6a70334af04c836f2d1b3.jpg)


# 键入你的 Internet服务提供商(ISP)提供的信息

拨打电话号码(D):

![image](https://cdn-mineru.openxlab.org.cn/result/2026-05-07/ddc46009-c76f-41b2-96e4-f27dbef864f4/e31c947da88635e9a21d7ef2a99640dd6d3eaae76856b2020819a0590cf6531d.jpg)


拨号规则

用户名(U):

[你的 ISP 给你的名称]

密码(P):

[你的ISP 给你的密码]

□显示字符(S)

□记住此密码(R)

连接名称(N):

拨号连接

![image](https://cdn-mineru.openxlab.org.cn/result/2026-05-07/ddc46009-c76f-41b2-96e4-f27dbef864f4/ef022b0fcb0cb6bcaca9f31d0e2675a93734f426c8115fc4849da7cc490bfa46.jpg)


□允许其他人使用此连接(A)

这个选项允许可以访问这台计算机的人使用此连接。

我没有ISP

连接(C)

取消


图 12：配置连接


# 6.2.2.3. 配置拨号工具

在窗口中的“拨号(I)”中输入字符（例如*99#），单击“属性(O)”按钮，配置“标准 19200 bps 调制解调器（COM10）”。然后在“最高速度(bps)(M)”的下拉列表中选择“115200”。单击“确定”按钮完成配置。有关详细信息。可参考下图。

![image](https://cdn-mineru.openxlab.org.cn/result/2026-05-07/ddc46009-c76f-41b2-96e4-f27dbef864f4/12483087e87c222243df0b9d82c07efcbb1b753cbf883fa16710bbeec35fd4d7.jpg)



图13：配置拨号上网工具


# 6.2.2.4. 建立拨号上网连接

配置完成后单击“拨号(D)”按钮，界面将弹出提示框“正在验证用户名和密码”，弹出框快速弹出“已连接”时表示拨号连接。连接状态界面图如下图所示。

![image](https://cdn-mineru.openxlab.org.cn/result/2026-05-07/ddc46009-c76f-41b2-96e4-f27dbef864f4/641941942c3d0eb52ec941741e559b41effe0a8aa70abd5708418cc7cf0cc415.jpg)



图 14：正在连接到拨号连接


![image](https://cdn-mineru.openxlab.org.cn/result/2026-05-07/ddc46009-c76f-41b2-96e4-f27dbef864f4/769997c22f2e089a4c643d2da77c90915674d5f6b1f534ee3b1558cbfdcbb4a3.jpg)



图 15：拨号连接成功


# 7 附录 参考文档及术语缩写


表 2：参考文档


<table><tr><td>文档名称</td></tr><tr><td>[1] QuectelburnTSLTE5GLinuxUSBDriver用户指导</td></tr></table>


表 3：术语缩写


<table><tr><td>缩写</td><td>英文全称</td><td>中文全称</td></tr><tr><td>APN</td><td>Access Point Name</td><td>接入点名称</td></tr><tr><td>CHAP</td><td>Challenge Handshake Authentication Protocol</td><td>询问握手认证协议</td></tr><tr><td>DCD</td><td>Data Carrier Detection</td><td>数据载波检测</td></tr><tr><td>DNS</td><td>Domain Name Server</td><td>域名系统</td></tr><tr><td>DTR</td><td>Data Terminal Ready</td><td>数据终端就绪</td></tr><tr><td>GPRS</td><td>General Packet Radio Service</td><td>通用分组无线业务</td></tr><tr><td>GSM</td><td>Global System of Mobile Communication</td><td>全球移动通信系统</td></tr><tr><td>IP</td><td>Internet Protocol</td><td>网络协议</td></tr><tr><td>IPCP</td><td>IP Control Protocol</td><td>IP 控制协议</td></tr><tr><td>LCP</td><td>Link Control Protocol</td><td>链路控制协议</td></tr><tr><td>MCU</td><td>Micro Control Unit</td><td>微控制单元</td></tr><tr><td>MS</td><td>Mobile Station</td><td>移动台</td></tr><tr><td>PAP</td><td>Password Authentication Protocol</td><td>密码认证协议</td></tr><tr><td>PDP</td><td>Packet Data Protocol</td><td>分组数据协议</td></tr><tr><td>PIN</td><td>Personal Identification Number</td><td>个人识别号码</td></tr><tr><td>PPP</td><td>Point-to-Point Protocol</td><td>点对点协议</td></tr><tr><td>RI</td><td>Ring Indicator</td><td>振铃指示器</td></tr><tr><td>TA</td><td>Terminal Adapter</td><td>终端适配器</td></tr><tr><td>TE</td><td>Terminal Equipment</td><td>终端设备</td></tr><tr><td>UART</td><td>Universal Asynchronous Receiver Transmitter</td><td>通用异步收发传输器</td></tr><tr><td>(U)SIM</td><td>(Universal) Subscriber Identity Module</td><td>（通用）用户识别模块</td></tr></table>