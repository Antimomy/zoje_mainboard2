# LTE Standard(A)系列

# AT 命令手册

LTE Standard 模块系列

版本：1.3

日期：2025-07-21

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

版权所有 $\circledcirc$ 上海移远通信技术股份有限公司 2025，保留一切权利。

Copyright $\circledcirc$ Quectel Wireless Solutions Co., Ltd. 2025. 

# 文档历史


修订记录


<table><tr><td>版本</td><td>日期</td><td>作者</td><td>变更表述</td></tr><tr><td>-</td><td>2021-09-10</td><td>Yule DENG/Isaac SHI</td><td>文档创建</td></tr><tr><td>1.0</td><td>2021-12-13</td><td>Yule DENG/Isaac SHI</td><td>受控版本</td></tr><tr><td>1.1</td><td>2022-02-21</td><td>Yule DENG/Isaac SHI</td><td>1. 增加文档适用模块EC200A系列、EC800N-CN和EG915N-EU。2. 删除A/。3. 删除AT+QCELL。4. 新增EC200A系列暂不支持打开或关闭URC缓存相关批注（第4.3.9章）。5. 更新AT+QINDCFG的参数&lt;urctype&gt;的取值（第4.4章）。6. 更新AT+CPBW的示例（第8.5章）。7. 更新AT+CGSMS的参数&lt;service&gt;的默认值为3（第10.13章）。8. 新增批注（第4.3.9章）。9. 更新URC汇总（第12.7章）。</td></tr><tr><td>1.2</td><td>2024-09-27</td><td>Ford ZHANG</td><td>1. 更新适用模块：·新增EC200M-CN、EC600M系列、EC800M-CN、EG810M系列、EC600K-CN、EC800K-CN、EG800K系列、EG912N-EN和EG950A系列；·删除EOL项目：EC200S系列、EC200T系列、EC600S-CN、EC800N-CN和EG912Y-EU；·更新EG915N-EU为EG915N系列；·更新EC200N-CN为EC200N系列。2. 完善AT示例声明（第1.9章）。3. 新增AT+IPR命令中参数&lt;rate&gt;的取值0（第3.4章）。</td></tr></table>

4. 更新如下扩展命令的最大响应时间为150 秒：

AT+QCFG $| = ^ { \prime }$ gprsattach"（第 4.3.1 章）

AT+QCFG $| = ^ { \prime }$ "nwscanmode"（第 4.3.2 章）

AT+QCFG $= ^ { \prime }$ "nwscanseq"（第 4.3.3 章）

AT+QCFG $| = ^ { \prime }$ "roamserviceex"（第 4.3.4 章）

AT+QCFG $| = ^ { \prime }$ "servicedomain"（第 4.3.5）

AT+QCFG $| = ^ { \prime }$ "band"（第 4.3.6 章）

5. 更新 AT+QCFG $| = "$ roamservice"为 AT+QCFG="roamserviceex"（第 4.3.4 章）。

6. 更新 AT+QCFG $| = ^ { \prime }$ "band"的参数<bandval>的描述和参数<ltebandval>的取值（第 4.3.6 章）。

7. 更新 AT+QCFG="urcdelay"的参数<time>单位为毫秒（第 4.3.8 章）。

8. 更新 AT+COPS 的最大超时时间为 300 秒（第 6.1章）。

9. 新增如下AT 命令：

AT+QCFG="ims"（第 4.3.17 章）

AT+QCFG $= ^ { \prime }$ "fota/times"（第 4.3.18 章）

AT+QDSIM（第 5.12 章）

AT+QCEERCATCFG（第 10.18 章）

AT+CBC（第 11.4 章）

AT+QADC（第 11.5 章）

10. 新增 $A T + C P O L$ 的参数：<NG-RAN>和<RESERVE>（第 6.4 章）。

11. 新增 IPV6 地址不能在路由器之间传递的前提情况备注（第10.9章）。

12. 新增部分软件版本不支持如下命令的备注：

AT+QPPPDROP（第 2.25 章）

AT+CPAS（第 4.1 章）

AT+QCFG（第 4.3 章）

AT+COPN（第 6.5 章）

ATD（第 7.2 章）

AT+COLP（第 7.3 章）

AT+CHUP（第 7.5 章）

AT+CLCC（第 7.9 章）

AT^DSCI（第 7.10 章）

AT+CPBF（第 8.2 章）

AT+CPBR（第 8.3 章）

AT+CPBS（第 8.4 章）

AT+CPBW（第 8.5 章）

短消息相关命令（第9章）

AT+CGQREQ（第 10.3 章）

AT+CGQMIN（第 10.4 章）

AT+CGEQREQ（第 10.5 章）

<table><tr><td></td><td></td><td></td><td>● AT+CGEQMIN（第10.6章）</td></tr><tr><td></td><td></td><td></td><td>● AT+CGCLASS（第10.10章）</td></tr><tr><td></td><td></td><td></td><td>● AT+CGSMS（第10.13章）</td></tr><tr><td></td><td></td><td></td><td>1. 新增适用模块EG600AK-CN、EG800AK系列和EG915K-EU。</td></tr><tr><td></td><td></td><td></td><td>2. 新增AT+QURCCFG中&lt;urc_port_value&gt;参数的取值&quot;All&quot;及相关支持情况备注（第2.24章）。</td></tr><tr><td></td><td></td><td></td><td>3. 更新AT+QCFG=&quot;gprsattach&quot;支持的参数（第4.3.1章）。</td></tr><tr><td></td><td></td><td></td><td>4. 新增AT+QCFG=&quot;roamserviceex&quot;中参数&lt;roam_modeex&gt;的相关备注（第4.3.4章）。</td></tr><tr><td></td><td></td><td></td><td>5. 更新AT+QCFG=&quot;urcdelay&quot;中&lt;time&gt;的取值范围并新增相关备注（第4.3.8章）。</td></tr><tr><td>1.3</td><td>2025-07-21</td><td>Ford ZHANG/Yule DENG</td><td>6. 更新AT+QCFG=&quot;usbnet&quot;中&lt;net&gt;的取值说明（第4.3.10章）。</td></tr><tr><td></td><td></td><td></td><td>7. 新增AT+QCFG=&quot;ims&quot;中&lt;ims_conf&gt;参数取值情况的相关备注（第4.3.17章）。</td></tr><tr><td></td><td></td><td></td><td>8. 新增如下AT命令：● AT+QCFG=&quot;BIP&quot;（第4.3.19章）● AT+QCFG=&quot;sleepind/drx&quot;（第4.3.20章）</td></tr><tr><td></td><td></td><td></td><td>9. 新增部分软件版本不支持呼叫相关命令的备注（第7章）。</td></tr><tr><td></td><td></td><td></td><td>10. 更新AT+CMGL的最大响应时间（第9.6章）。</td></tr></table>

# 目录

文档历史 ....

目录 .....

表格索引... .. 10

1 引言 ... .11

1.1. 适用模块. . 11

1.2. 定义 . . 12

1.3. AT 命令语句.. . 12

1.4. AT 命令响应.. . 13

1.5. 支持的字符集.. .13

1.6. AT 命令端口. . 14

1.7. 未经请求的结果码 . 14

1.8. 关闭程序.. .14

1.9. AT 示例声明.. .14

2 通用命令.... .15

2.1. ATI 显示 MT 的 ID 信息. .15

2.2. $\mathsf { A T } { + } \mathsf { G M }$ 请求制造商信息. . 16

2.3. $\mathsf { A T } { + } \mathsf { G M M }$ 请求 TA 型号 ID. .16

2.4. $\mathsf { A T } { + } \mathsf { G M R }$ 请求 TA 固件版本 ID . .17

2.5. AT+CGMI 请求制造商信息 .17

2.6. AT+CGMM 请求 TA 型号 ID . . 18

2.7. AT+CGMR 请求 TA 固件版本 ID. . 18

2.8. $A T + G S N$ 请求国际移动设备识别码（IMEI 号） . 19

2.9. $A T + C G S N$ 请求国际移动设备识别码（IMEI 号） .20

2.10. AT&F 重置 AT 命令设置为出厂设置 . 20

2.11. AT&V 显示当前配置. .21

2.12. AT&W 存储当前设置到用户自定义配置文件. . 22

2.13. ATZ 从用户定义配置文件还原所有AT命令设置. .22

2.14. ATQ 设置结果码回显模式. .23

2.15. ATV TA 响应格式 .. .23

2.16. ATE 设置命令回显模式. .25

2.17. ATS3 设置命令行终止符. .25

2.18. ATS4 设置响应格式字符. .26

2.19. ATS5 设置命令行编辑字符 . .26

2.20. ATX 设置 CONNECT 结果码格式和检测呼叫进程 .27

2.21. AT+CFUN 设置功能模式 . .28

2.22. AT+CMEE 设置错误讯息格式.. .29

2.23. AT+CSCS 选择 TE 字符集 .. 30

2.24. AT+QURCCFG 配置 URC 指示选项 . .31

2.25. AT+QPPPDROP 终止 PPP 连接. . 33

3 串口控制命令... .34

3.1. AT&C 设置 DCD 信号模式.. .. 34

3.2. AT&D 设置 DTR 信号模式 . .34

3.3. AT+IFC 设置串口的流控方式.. . 35

3.4. AT+IPR 设置固定的串口通信波特率. .36

# 4 状态控制命令.... .. 38

4.1. AT+CPAS 查询 ME 活动状态.. . 38

4.2. AT+CEER 上报扩展错误 . . 39

4.3. AT+QCFG 扩展命令 . .40

4.3.1. AT+QCFG="gprsattach" 配置 GPRS 附着模式 . .41

4.3.2. AT+QCFG $| = ^ { \prime }$ "nwscanmode" 配置网络搜索模式. . 42

4.3.3. AT+QCFG $| = ^ { \prime }$ "nwscanseq" 配置网络搜索顺序. .43

4.3.4. AT+QCFG $= ^ { \prime }$ "roamserviceex" 配置漫游状态下的相关功能. .44

4.3.5. AT+QCFG $= ^ { \prime }$ "servicedomain" 配置服务域 . . 45

4.3.6. AT+QCFG $| = ^ { \prime }$ "band" 配置频段 . . 46

4.3.7. AT+QCFG="urc/ri/other" 设置其他 URC 上报时的 RI 行为 . .47

4.3.8. AT+QCFG="urcdelay" 设置 URC 延迟时间. .48

4.3.9. AT+QCFG="urc/cache" 打开/关闭 URC 缓存. . 49

4.3.10. AT+QCFG $= ^ { \prime }$ "usbnet" 配置网卡接口 . .50

4.3.11. AT+QCFG $\mathrm { i } = \mathrm { \ " }$ "ppp/termframe" 启用/禁用 PPP TERM 帧发送功能 .51

4.3.12. AT+QCFG="airplanecontrol" 启用/禁用通过 W_DISABLE#控制飞行模式.. . 52

4.3.13. AT+QCFG $=$ "urc/ri/ring" 设置来电 URC 上报时的 RI 行为 .54

4.3.14. AT+QCFG $| = ^ { \prime }$ "risignaltype" RI 信号输出载体 . . 55

4.3.15. AT+QCFG $= ^ { \prime }$ ''uart2ipr'' 配置波特率 . .56

4.3.16. AT+QCFG="nat" 配置网卡工作模式.. . 57

4.3.17. AT+QCFG $\mathrm { i } = \mathrm { \ " }$ "ims" 配置 IMS 功能. . 58

4.3.18. AT+QCFG $= ^ { \prime }$ "fota/times" 配置 HTTP 方式 FOTA 下载的连接超时时间 . 59

4.3.19. AT+QCFG $| = ^ { \prime }$ "BIP" 配置 BIP 功能. .60

4.3.20. AT+QCFG $= ^ { \prime }$ "sleepind/drx" 设置 SLEEP IND 引脚是否受 DRX 休眠影响. .. 61

# 4.4. AT+QINDCFG 控制 URC 上报 . .62

# 5 (U)SIM 卡相关命令... .. 65

5.1. AT+CIMI 查询 IMSI. . 65

5.2. AT+CLCK 功能锁定. .66

5.3. AT+CPIN PIN 管理 . . 68

5.4. AT+CPWD 修改密码. .69

5.5. AT+CSIM 通用(U)SIM 卡访问.. .. 71

5.6. AT+CRSM (U)SIM 卡受限访问. .72

5.7. AT+QCCID 查询 ICCID . .73

5.8. AT+QPINC 获取 PIN 剩余重试次数.. . 73

5.9. AT+QINISTAT 查询(U)SIM 卡初始化状态. .. 74

5.10. AT+QSIMDET (U)SIM 卡检测 . .. 75

5.11. AT+QSIMSTAT (U)SIM 卡插拔状态上报 . .76

5.12. AT+QDSIM 选择(U)SIM 卡.. .78

# 6 网络服务命令.... .. 80

6.1. AT+COPS 选择运营商. .80

6.2. AT+CREG CS 域网络注册状态 . . 82

6.3. AT+CSQ 查询信号强度.. .83

6.4. AT+CPOL 配置首选运营商列表. . 85

6.5. AT+COPN 查询运营商名称列表. .86

6.6. AT+CTZU 自动更新时区. .87

6.7. AT+CTZR 上报时区变化. .88

6.8. AT+QLTS 获取通过网络同步的最新时间.. .90

6.9. AT+QNWINFO 查询网络信息. .91

# 7 呼叫相关命令.... .. 94

7.1. ATA 呼叫应答. .94

7.2. ATD 发起呼叫 .. .95

7.3. $_ { A T + C O L P }$ 被叫线路识别显示 . .. 97

7.4. ATH 挂断现有连接. .98

7.5. AT+CHUP 挂断语音通话 . .98

7.6. ${ \mathrel { + { + } } } { \mathrel { - { } } }$ 从数据模式切换至命令模式. .99

7.7. ATO 从命令模式切换至数据模式. . 100

7.8. ATS0 设置自动应答前振铃次数. .100

7.9. AT+CLCC 查询当前 ME 呼叫 . ..101

7.10. AT^DSCI 指示呼叫状态 . . 103

# 8 电话本相关命令... .. 106

8.1. AT+CNUM 查询本机号码. .106

8.2. AT+CPBF 搜索电话本 . .107

8.3. AT+CPBR 读取电话本条目. . 108

8.4. AT+CPBS 设置电话本存储器 . .109

8.5. AT+CPBW 写入电话本 . . 110

# 9 短消息相关命令.... ..113

9.1. AT+CSMS 选择短消息服务类型 . 113

9.2. AT+CMGF 配置短消息模式.. . 114

9.3. AT+CSCA 设置短消息服务中心地址 . . 115

9.4. AT+CPMS 配置短消息首选存储位置. . 116

9.5. AT+CMGD 删除短消息. . 118

9.6. AT+CMGL 按状态读取短消息. . 119

9.7. AT+CMGR 按照索引读取短消息 .122

9.8. AT+CMGS 发送短消息 . .125

9.9. AT+CMMS 发送多条短消息.. .127

9.10. AT+CMGW 存储短消息 . .128

9.11. AT+CMSS 从存储器发送短消息 .130

9.12. AT+CNMA 新短消息确认. .131

9.13. AT+CNMI 设置短消息上报方式. .133

9.14. AT+CSCB 选择小区广播消息类型. .135

9.15. AT+CSDH 设置文本模式下参数显示.. .. 136

9.16. AT+CSMP 设置短消息文本模式参数.. .137

9.17. AT+QCMGS 发送级联短消息. .138

9.18. AT+QCMGR 读取级联短消息. . 139

# 10 分组域命令 ... .. 142

10.1. AT+CGATT PS 域附着或去附着. .. 142

10.2. AT+CGDCONT 定义 PDP 上下文 . . 143

10.3. AT+CGQREQ 服务质量参数（请求的） . 145

10.4. AT+CGQMIN 服务质量参数（最低可接受的） . 148

10.5. AT+CGEQREQ 3G 服务质量参数（请求的） . 150

10.6. AT+CGEQMIN 3G 服务质量参数（最低可接受） .. 154

10.7. AT+CGACT PDP 上下文激活/去激活. .158

10.8. AT+CGDATA 进入数据传输状态. ..159

10.9. AT+CGPADDR 显示 PDP 地址.. . 160

10.10. AT+CGCLASS GPRS 移动站点等级.. .161

10.11. AT+CGREG PS 域网络注册状态.. .162

10.12. AT+CGEREP 分组域事件上报 . .164

10.13. AT+CGSMS 选择 MO 短消息服务.. ..166

10.14. AT+CEREG EPS 网络注册状态 . .167

10.15. AT $^ { + }$ QGDCNT 流量统计.. .168

10.16. AT+QAUGDCNT 自动保存流量统计 . .170

10.17. AT+QNETDEVCTL 连接 USB 网卡. . 171

10.18. AT $^ { + }$ QCEERCATCFG 配置 2G/4G 下 AT+CEER 返回格式. . 172

# 11 硬件相关命令... ..174

11.1. AT+QPOWD 关闭模块.. ..174

11.2. AT+CCLK 实时时钟. . 175

11.3. AT+QSCLK 禁用/启用睡眠模式. .176

11.4. AT+CBC 查询/读取电池充电信息. .176

11.5. AT+QADC 读取 ADC 值 . .177

# 12 附录 ... .. 179

12.1. 术语缩写.. .179

12.2. AT&F 影响到的 AT 命令及参数.. .183

12.3. AT&W 影响到的 AT 命令及参数 . .185

12.4. ATZ 影响到的 AT 命令及参数. .185

12.5. CME ERROR 错误码汇总. .186

12.6. CMS ERROR 错误码汇总. ..188

12.7. URC 汇总 .190

12.8. SMS 字符集转换 .192

12.9. AT+CEER 扩展错误报告列表. .198

# 表格索引

表 1：适用模块. ..11

表 2：AT命令类型. . 12

表 3：AT&V 响应. . 21

表 4：ATV0&ATV1结果代码数值等效项和简要说明 . 24

表 5：延迟类别. . 147

表 6：术语缩写. 179

表 7：AT&F影响到的AT命令及参数.. 183

表 8：AT&W影响到的AT命令及参数. 185

表 9：ATZ 影响到的AT 命令及参数.. 185

表 10：+CME ERROR: <err>错误码描述. . 186

表 11：+CMS ERROR: <err>错误码描述 . 188

表 12：URC 汇总 190

表 13：SMS文本输入和输出方式.. 192

表 14：输入转换表（DCS 为 GSM 7-bit 且 AT+CSCS="GSM"） 193

表 15：输出转换表（DCS 为 GSM 7-bit 且 AT+CSCS="GSM"） 193

表 16：GSM扩展字符（GSM 编码） . 194

表 17：输入转换表（DCS 为 GSM 7-bit 且 AT+CSCS="IRA"） . 195

表 18：IRA 扩展字符. 196

表 19：输出转换表（DCS 为 GSM 7-bit 且 AT+CSCS="IRA"） 196

表 20：GSM 扩展字符（ISO-8859-1/Unicode） 197

表 21：AT+CEER 扩展错误报告列表.. 198

# 1 引言

本文档介绍移远通信 LTE Standard(A)系列模块支持的 AT 命令集。

# 1.1. 适用模块


表 1：适用模块


<table><tr><td>模块系列</td><td>模块</td></tr><tr><td rowspan="15">LTE Standard(A)</td><td>EC200A 系列</td></tr><tr><td>EC200M-CN</td></tr><tr><td>EC200N 系列</td></tr><tr><td>EC600K-CN</td></tr><tr><td>EC600M 系列</td></tr><tr><td>EC600N-CN</td></tr><tr><td>EC800K-CN</td></tr><tr><td>EC800M-CN</td></tr><tr><td>EG600AK-CN</td></tr><tr><td>EG800AK 系列</td></tr><tr><td>EG800K 系列</td></tr><tr><td>EG810M 系列</td></tr><tr><td>EG912N-EN</td></tr><tr><td>EG915K-EU</td></tr><tr><td>EG915N 系列</td></tr></table>

EG950A 系列

# 1.2. 定义

<CR> 回车符。

<LF> 换行符。

<…> 参数名称。实际命令行中不包含尖括号。

⚫ […] 可选参数或TA信息响应的可选部分。实际命令行中不包含方括号。若无特别说明，配置命令中的可选参数被省略时，将默认使用其之前已设置的值或其默认值。

下划线 参数的默认设置。

# 1.3. AT 命令语句

前缀 AT 或 at 必须加在每个命令行的开头。输入<CR>将终止命令行。通常，命令后面跟随形式为<CR><LF><response><CR><LF> 的响应。在本文档中表现命令和响应的表格中，省略了<CR><LF>，仅显示命令和响应。

模块实现的AT命令可以在语法上分为三类：基础类、S参数类和扩展类，如下所列。

# 基础类

基础类 AT 命令的格式为 AT<x><n>或 AT&<x><n>，其中<x>是命令，<n>是该命令的参数。以ATE<n>为例，DCE 会根据<n>的取值确定是否将接收到的字符回显给DTE。若<n>为可选参数，则其被省略时将使用其默认值。

# S参数类

此类AT 命令格式有ATS<n>=<m>，其中<n>是S寄存器的索引，<m>是赋予的参数值。

# 扩展类

扩展类AT命令可以在多种模式下运行，如下表所示：


表 2：AT 命令类型


<table><tr><td>AT命令类型</td><td>语句</td><td>描述</td></tr><tr><td>测试命令</td><td>AT+?</td><td>测试是否存在相应的命令，并返回有关其参数的类型、值或范围的信息。</td></tr><tr><td>查询命令</td><td>AT+?</td><td>查询相应命令的当前参数值。</td></tr><tr><td>设置命令</td><td>AT+&lt;cmd&gt;=&lt;p1&gt;[,&lt;p2&gt;[,&lt;p3&gt;[...]]]</td><td>设置用户可定义的参数值。</td></tr><tr><td>执行命令</td><td>AT+&lt;cmd&gt;</td><td>返回特定的参数信息或执行特定的操作。</td></tr></table>

可以用分号（;）将多个命令放在同一行。此时只有第一个命令带有AT 前缀。命令可以是大写或小写。

输入 AT 命令时，可以忽略空格。但以下情况除外：

带引号的字符串内；

不带引号的字符串或数字参数内；

IP 地址内；

在 AT 命令名称中的 $=$ 、? 或 $\Rightarrow$ 内。

输入 AT 命令时，至少需要一个回车符。换行符会被忽略，因此在输入时允许使用一个回车符/换行符对。

若只输入了AT 标记，未携带命令，则会返回 OK；若输入的是无效命令，则会返回ERROR。

对于可选参数，除非明确说明，否则需要一直输入到最后一个可选参数为止。

# 1.4. AT 命令响应

当AT命令处理器处理完一条命令后，会返回OK、ERROR 或+CME ERROR: <err>，表示已经准备好接收新命令。在返回最终的 OK，ERROR或+CME ERROR: <err>之前，会发送请求的响应消息。

以下是响应消息的格式：

```html
<CR><LF>+CMD1: <parameters><CR><LF> <CR><LF>OK<CR><LF> 
```

或者

```html
<CR><LF><parameters><CR><LF> <CR><LF>OK<CR><LF> 
```

# 1.5. 支持的字符集

模块的AT命令接口默认使用 GSM字符集，其支持的字符集如下：

GSM format 

UCS2 

IRA 

可以使用 AT+CSCS（3GPP TS 27.007）来配置和查询字符集，并在 3GPP TS 27.005 中对其进行定义。字符集会影响SMS和 SMS广播消息的发送和接收，以及电话簿条目文本字段的输入和显示。

# 1.6. AT 命令端口

主串口端口和两个USB端口（USB MODEM端口和USB AT端口）支持AT 命令通信和数据传输。

# 1.7. 未经请求的结果码

作为未经请求的结果码和上报消息，URC 是由模块发出的报告消息，无需 TE 请求，并且在发生特定事件时自动发布，而不会作为与已执行的 AT 命令相关的响应的一部分发出。导致URC 上报的特定事件包括来电（RING）、收到短消息、高/低压警报和高/低温警报等。

# 1.8. 关闭程序

通过执行 AT+QPOWD 来关闭模块是最安全方式，因此推荐使用此方法来关闭模块。通过让模块从网络注销并允许软件在断开电源连接之前进入安全的数据状态来实现此过程。

发送 AT+QPOWD 后，请勿执行任何其他 AT 命令。成功执行命令后，模块将输出消息 POWEREDDOWN，然后进入关机状态。为了避免数据丢失，建议在输出URC POWERED DOWN后等待3秒以断开电源。若 65 秒后仍未收到POWER DOWN，则必须强制断开电源。

# 1.9. AT 示例声明

本文中的示例仅为方便用户了解AT命令的使用方法，不构成移远通信对终端流程设计的建议或意见，也不代表模块应被设置成相应示例中的状态。某些AT 命令存在多个示例，这些示例之间不存在承接关系或连续性。AT 命令示例中存在的URL、域名、IP地址、用户名/账号以及密码等（若有），仅为示意以供说明之用；实际使用时须根据实际情况进行修改。

# 2 通用命令

# 2.1. ATI 显示 MT 的 ID 信息

该命令用于提供MT的ID信息。


ATI 显示 MT 的 ID 信息


<table><tr><td>执行命令
ATI</td><td>响应
Quectel
&lt;objectID&gt;Revision: &lt;revision&gt;OK</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>-</td></tr><tr><td>参考
V.25ter</td><td></td></tr></table>

# 参数

<objectID> 字符串类型。设备类型的标识符。

<revision> 字符串类型。MT 固件版本的 ID信息。

# 举例

ATI 

Quectel 

EC200NCN 

Revision: EC200NCNAAR03A01M08 

OK 

# 2.2. AT+GMI 请求制造商信息

该命令与 $_ { A T + C G M I }$ 的作用相同，用于返回制造商ID 信息。


AT+GMI 请求制造商信息


<table><tr><td>测试命令
AT+GMI=?</td><td>响应
OK</td></tr><tr><td rowspan="2">执行命令
AT+GMI</td><td>响应
Quectel</td></tr><tr><td>OK</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>-</td></tr><tr><td>参考
V.25ter</td><td></td></tr></table>

# 2.3. AT+GMM 请求 TA 型号 ID

该命令与AT+CGMM的作用相同，用于返回TA 型号 ID信息。


AT+GMM 请求 TA 型号 ID


<table><tr><td>测试命令
AT+GMM=?</td><td>响应
OK</td></tr><tr><td rowspan="2">执行命令
AT+GMM</td><td>响应
&lt;objectId&gt;</td></tr><tr><td>OK</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>-</td></tr><tr><td>参考
V.25ter</td><td></td></tr></table>

# 参数

<objectID> 字符串类型。设备类型的标识符。

# 2.4. AT+GMR 请求 TA 固件版本 ID

该命令与 AT+CGMR 的作用相同，用于提供 TA 固件版本的 ID 信息。


AT+GMR 请求 TA 固件版本 ID


<table><tr><td>测试命令
AT+GMR=?</td><td>响应
OK</td></tr><tr><td rowspan="2">执行命令
AT+GMR</td><td>响应
&lt;revision&gt;</td></tr><tr><td>OK</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>-</td></tr><tr><td>参考
V.25ter</td><td></td></tr></table>

# 参数

<revision> 

字符串类型。TA固件版本的ID信息，包括行终止符，在信息文本中不得超过2048个字符。

# 举例

AT+GMR 

EC200NCNAAR03A01M08 

OK 

# 2.5. AT+CGMI 请求制造商信息

该命令与AT+GMI的作用相同，用于返回制造商信息。


AT+CGMI 请求制造商信息


<table><tr><td>测试命令</td><td>响应</td></tr><tr><td>AT+CGMI=?</td><td>OK</td></tr><tr><td>执行命令</td><td>响应</td></tr><tr><td>AT+CGMI</td><td>Quectel</td></tr><tr><td></td><td>OK</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>-</td></tr><tr><td>参考3GPP TS 27.007</td><td></td></tr></table>

# 2.6. AT+CGMM 请求 TA 型号 ID

该命令与 AT+GMM 的作用相同，用于返回 TA 型号 ID 信息。


AT+CGMM 请求 TA 型号 ID


<table><tr><td>测试命令
AT+CGMM=?</td><td>响应
OK</td></tr><tr><td rowspan="2">执行命令
AT+CGMM</td><td>响应
&lt;objectId&gt;</td></tr><tr><td>OK</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>-</td></tr><tr><td>参考
3GPP TS 27.007</td><td></td></tr></table>

# 参数

<objectID> 字符串类型。设备类型的标识符。

# 2.7. AT+CGMR 请求 TA 固件版本 ID

该命令与AT+GMR 的作用相同，用于提供TA固件版本 ID 信息。


AT+CGMR 请求 TA 固件版本 ID


<table><tr><td>测试命令</td><td>响应</td></tr><tr><td>AT+CGMR=?</td><td>OK</td></tr><tr><td>执行命令</td><td>响应</td></tr><tr><td>AT+CGMR</td><td>&lt;revision&gt;</td></tr><tr><td></td><td>OK</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>-</td></tr><tr><td>参考3GPP TS 27.007</td><td></td></tr></table>

# 参数

<revision> 字符串类型。产品固件版本的ID 信息，包括行终止符，在信息文本中不得超过 2048个字符。

# 2.8. AT+GSN 请求国际移动设备识别码（IMEI 号）

该命令与 AT+CGSN 的作用相同，用于返回 ME 的国际移动设备识别码（IMEI 号），允许用户识别单个 ME设备。

<table><tr><td colspan="2">AT+GSN 请求国际移动设备识别码（IMEI号）</td></tr><tr><td>测试命令</td><td>响应</td></tr><tr><td>AT+GSN=?</td><td>OK</td></tr><tr><td>执行命令</td><td>响应</td></tr><tr><td>AT+GSN</td><td></td></tr><tr><td></td><td>OK</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>-</td></tr><tr><td>参考</td><td></td></tr><tr><td>V.25ter</td><td></td></tr></table>

# 参数

<IMEI> 字符串类型。ME 的IMEI号。

# 备注

每台 ME 设备的序列号（IMEI号）不同，因此可以用来识别 ME。

# 2.9. AT+CGSN 请求国际移动设备识别码（IMEI 号）

该命令与AT+GSN的作用相同，用于返回ME的国际移动设备识别码（IMEI号）。


AT+CGSN 请求国际移动设备识别码（IMEI 号）


<table><tr><td>测试命令
AT+CGSN=?</td><td>响应
OK</td></tr><tr><td rowspan="2">执行命令
AT+CGSN</td><td>响应
&lt;IMEI&gt;</td></tr><tr><td>OK</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>-</td></tr><tr><td>参考
3GPP TS 27.007</td><td></td></tr></table>

# 参数

<IMEI> 

字符串类型。ME 的IMEI号。

# 备注

每台 ME 设备的序列号（IMEI 号）不同，因此可以用来识别 ME。

# 2.10. AT&F 重置 AT 命令设置为出厂设置

该命令用于将AT 命令设置重置为制造商指定的默认值（详情参考表7）。


AT&F 重置 AT 命令设置为出厂设置


<table><tr><td>执行命令
AT&amp;F[&lt;value&gt;]</td><td>响应
OK</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>-</td></tr><tr><td>参考
V.25ter</td><td></td></tr></table>

# 参数

<table><tr><td colspan="2">整型。</td></tr><tr><td>0</td><td>将所有AT命令设置重置为出厂设置</td></tr></table>

# 2.11. AT&V 显示当前配置

该命令用于显示一些AT命令参数的当前配置（详情参考表3），包括不可读的单字母AT 命令参数。

<table><tr><td colspan="2">AT&amp;V 显示当前配置</td></tr><tr><td>执行命令</td><td>响应</td></tr><tr><td>AT&amp;V</td><td>OK</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>-</td></tr><tr><td>参考</td><td></td></tr><tr><td>V.25ter</td><td></td></tr></table>

# 表 3：AT&V 响应

<table><tr><td>AT&amp;V</td></tr><tr><td>&amp;C: 1</td></tr><tr><td>&amp;D: 2</td></tr><tr><td>&amp;F: 0</td></tr><tr><td>&amp;W: 0</td></tr><tr><td>E: 1</td></tr><tr><td>Q: 0</td></tr><tr><td>V: 1</td></tr><tr><td>X: 4</td></tr><tr><td>Z: 0</td></tr><tr><td>S0: 0</td></tr><tr><td>S3: 13</td></tr><tr><td>S4: 10</td></tr><tr><td>S5: 8</td></tr><tr><td>S6: 2</td></tr><tr><td>S7: 0</td></tr><tr><td>S8: 2</td></tr><tr><td>S10: 15</td></tr><tr><td>OK</td></tr></table>

# 2.12. AT&W 存储当前设置到用户自定义配置文件

该命令用于将当前的AT命令设置存储到 NVM中的用户自定义配置文件中（详情参考表8）。在上电或执行ATZ时，将从用户自定义的配置文件中自动恢复AT命令设置。


AT&W 存储当前设置到用户自定义配置文件


<table><tr><td>执行命令
AT&amp;W [&lt;n&gt;]</td><td>响应
OK</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>-</td></tr><tr><td>参考
V.25ter</td><td></td></tr></table>

# 参数

<n> 整型。

0 配置文件编号。用于存储当前的AT命令设置

# 2.13. ATZ 从用户定义配置文件还原所有AT 命令设置

该命令用于将AT 命令设置重置为制造商的默认设置，与AT&F 类似。若之前已将AT命令设置存储在AT&W中，则从NVM中的用户定义配置文件中还原AT命令设置（详情参考表8）。

同一命令行的任何其他AT 命令都可以忽略。


ATZ 从用户定义配置文件还原所有 AT 命令设置


<table><tr><td>执行命令
ATZ[&lt;value&gt;]</td><td>响应
OK</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>-</td></tr><tr><td>参考
V.25ter</td><td></td></tr></table>

# 参数

<value> 整型。

0 重置配置文件编号为0

# 2.14. ATQ 设置结果码回显模式

该命令用于控制是否将结果码发送到 TE，作为响应发送的其他信息不受影响。


ATQ 设置结果码回显模式


<table><tr><td>执行命令
ATQ&lt;n&gt;</td><td>响应
若&lt;n&gt;=0:
OK
若&lt;n&gt;=1:
(无)</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>该命令立即生效;
执行AT&amp;W后将保存参数配置。</td></tr><tr><td>参考
V.25ter</td><td></td></tr></table>

# 参数

<n> 整型。

0 TA 发送结果码

1 结果码被禁止而不发送

# 2.15. ATV TA 响应格式

该命令用于确定与AT 命令结果码和信息响应一起发送的首尾的内容。

表4列出了结果码，其数值等效项以及每种用法的简要说明。


ATV TA 响应格式


<table><tr><td>执行命令
ATV=value&gt;</td><td>响应
若=value&gt;=0:
0
若=value&gt;=1:
OK</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>该命令立即生效;
执行AT&amp;W后将保存参数配置。</td></tr></table>

参考

V.25ter 

# 参数

```txt
整型。
```

0 信息返回：<text><CR><LF>

短结果码格式：<numeric code><CR>

1 信息返回：<CR><LF><text><CR><LF>

长结果码格式：<CR><LF><verbose code><CR><LF>

# 举例

ATV1 //设置 $<\text{value}> = 1$ 。  
OK  
AT+CSQ  
+CSQ: 30,99  
OK //当 $\langle \text{value} \rangle = 1$ 时，结果码是 OK。  
ATV0 //设置 $\langle \text{value} \rangle = 0$ 。  
0  
AT+CSQ  
+CSQ: 30,99  
0 //当 $\langle \text{value} \rangle = 0$ 时，结果码是 0。


表 4：ATV0&ATV1结果代码数值等效项和简要说明


<table><tr><td>ATV1</td><td>ATV0</td><td>描述</td></tr><tr><td>OK</td><td>0</td><td>确认执行命令</td></tr><tr><td>CONNECT</td><td>1</td><td>已建立连接；DCE正从命令模式转换为数据模式</td></tr><tr><td>RING</td><td>2</td><td>DCE已检测到来自网络的来电信号</td></tr><tr><td>NO CARRIER</td><td>3</td><td>连接已终止或尝试建立连接失败</td></tr><tr><td>ERROR</td><td>4</td><td>无法识别命令，超过命令行最大字符长度，参数值无效或其他处理命令行的问题</td></tr><tr><td>NO DIALTONE</td><td>6</td><td>未检测到拨号音</td></tr><tr><td>BUSY</td><td>7</td><td>检测到占线（忙音）信号</td></tr><tr><td>NO ANSWER</td><td>8</td><td>使用了@（等待静默应答）拨号修饰符，连接计时器（S7）</td></tr></table>

计时结束前，未检测到远程振铃后的五秒静音。

# 2.16. ATE 设置命令回显模式

该命令用于控制TA是否在AT命令模式下回显从TE 接收的字符。


ATE 设置命令回显模式


<table><tr><td>执行命令
ATE-value&gt;</td><td>响应
OK</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>该命令立即生效;
执行AT&amp;W后将保存参数配置。</td></tr><tr><td>参考
V.25ter</td><td></td></tr></table>

# 参数

<value> 整型。是否回显从TE收到的字符。

0 关闭

1 开启

# 2.17. ATS3 设置命令行终止符

该命令用于确定TA识别的字符以终止输入的命令行。同时生成结果代码和信息文本以及通过ATS4设置的字符值。


ATS3 设置命令行终止符


<table><tr><td>查询命令
ATS3?</td><td>响应
&lt;n&gt;</td></tr><tr><td></td><td>OK</td></tr><tr><td>设置命令
ATS3=&lt;n&gt;</td><td>响应
OK</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>-</td></tr><tr><td>参考
V.25ter</td><td></td></tr></table>

# 参数

<n> 整型。命令行终止符。范围：0~127。（默认值 $1 3 = \mathsf { < C R > }$ ）。

# 2.18. ATS4 设置响应格式字符

该命令用于确定TA为结果代码和信息文本生成的字符，以及通过ATS3设置的命令行终止字符。


ATS4 设置响应格式字符


<table><tr><td>查询命令
ATS4?</td><td>响应
&lt;n&gt;</td></tr><tr><td></td><td>OK</td></tr><tr><td>设置命令
ATS4=&lt;n&gt;</td><td>响应
OK</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>-</td></tr><tr><td>参考
V.25ter</td><td></td></tr></table>

# 参数

<n> 整型。响应格式字符。范围：0~127。（默认值 ${ 1 0 = \angle L F > }$ ）。

# 2.19. ATS5 设置命令行编辑字符

该命令用于确定TA用来从AT命令行删除紧接前一个字符的编辑字符值（等同于退格键）。


ATS5 设置命令行编辑字符


<table><tr><td>查询命令
ATS5?</td><td>响应
&lt;n&gt;</td></tr><tr><td></td><td>OK</td></tr><tr><td>设置命令
ATS5=&lt;n&gt;</td><td>响应
OK</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>-</td></tr><tr><td>参考V.25ter</td><td></td></tr></table>

# 参数

<n> 整型。响应编辑字符。范围：0~127。（默认值 $\scriptstyle 8 = <$ Backspace>）。

# 2.20. ATX 设置 CONNECT 结果码格式和检测呼叫进程

该命令用于确定 TA 是否将特定的结果代码发送到 TE。它还控制 TA 在开始拨号时是否检测拨号音和占线（忙音）信号。

# ATX 设置 CONNECT 结果码格式和检测呼叫进程

<table><tr><td>执行命令
ATX(value)</td><td>响应
OK</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>该命令立即生效;
执行AT&amp;W后将保存参数配置。</td></tr><tr><td>参考
V.25ter</td><td></td></tr></table>

# 参数

<value> 整型。

0 仅返回 CONNECT 结果码，拨号音和忙音检测均禁用

1 仅返回 CONNECT <text>结果码，拨号音和忙音检测均禁用

2 返回 CONNECT <text>结果码，禁用忙音检测，启用拨号音检测

3 返回 CONNECT <text>结果码，禁用拨号音检测，启用忙音检测

4 返回 CONNECT <text>结果码，拨号音和忙音检测均启用

# 2.21. AT+CFUN 设置功能模式

此命令用于控制功能模式，同时还可以用于重置UE。


AT+CFUN 设置功能模式


<table><tr><td rowspan="2">测试命令
AT+CFUN=?</td><td>响应
+CFUN: (支持的&lt;fun&gt;列表), (支持的&lt;rst&gt;列表)</td></tr><tr><td>OK</td></tr><tr><td rowspan="2">查询命令
AT+CFUN?</td><td>响应
+CFUN: &lt;fun&gt;</td></tr><tr><td>OK</td></tr><tr><td rowspan="2">设置命令
AT+CFUN=&lt;fun&gt;[,,&lt;rst&gt;]</td><td>响应
OK</td></tr><tr><td>若出现任何错误与ME相关:
+CME ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>15秒,取决于网络状态</td></tr><tr><td>特性说明</td><td>-</td></tr><tr><td>参考
3GPP TS 27.007</td><td></td></tr></table>

# 参数

```txt
整型。功能模式。  
0 最小功能模式  
1 全功能模式  
3 禁用ME接收射频信号  
4 禁用ME发送和接收射频信号功能  
5 禁用(U)SIM  
整型。  
0 设置为<fun>功能模式前，不触发复位（<rst>省略时的默认设置）  
1 触发复位。复位后，该设备可以正常使用。该值仅适用于<fun>=1  
错误码。参考第12.5章。
```

# 举例

```txt
AT+CFUN=0 //设置UE为最小功能模式。  
OK  
AT+COPS?  
+COPS:0 //无网络。
```

```txt
OK  
AT+CPIN?  
+CME ERROR: 13 //U)SIM卡读取失败。  
AT+CFUN=1 //设置UE为全功能模式。  
OK  
+CPIN: SIM PIN  
AT+CPIN=1234  
OK  
+CPIN: READY  
+QUSIM: 1  
+QIND: PB DONE  
+QIND: SMS DONE  
AT+CPIN?  
+CPIN: READY  
OK  
AT+COPS?  
+COPS: 0,0,"CHINA MOBILE",7 //注册上网络。  
OK
```

# 2.22. AT+CMEE 设置错误讯息格式

该命令用于设置错误结果码的格式：ERROR、错误编号或详细消息，如+CME ERROR: <err>和+CMS ERROR: <err>。

# AT+CMEE 设置错误讯息格式

```txt
测试命令
AT+CMEE=? 响应
+CMEE: (支持的<n>列表)
OK
查询命令
AT+CMEE? 响应
+CMEE: <n>
OK
```

<table><tr><td>设置命令
AT+CMEE=&lt;n&gt;</td><td>响应
OK</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>-</td></tr><tr><td>参考
3GPP TS 27.007</td><td></td></tr></table>

# 参数

<table><tr><td colspan="2">整型。</td></tr><tr><td>0</td><td>禁用结果码</td></tr><tr><td>1</td><td>启用结果码，使用数值型取值</td></tr><tr><td>2</td><td>启用结果码，使用字符型取值</td></tr></table>

# 举例

<table><tr><td>AT+CMEE=0</td><td>//禁用结果码。</td></tr><tr><td>OK</td><td></td></tr><tr><td>AT+CPIN?</td><td></td></tr><tr><td>ERROR</td><td>//仅显示 ERROR。</td></tr><tr><td>AT+CMEE=1</td><td>//启用数值型结果错误码。</td></tr><tr><td>OK</td><td></td></tr><tr><td>AT+CPIN?</td><td></td></tr><tr><td>+CME ERROR: 10</td><td></td></tr><tr><td>AT+CMEE=2</td><td>//启用具有详细（字符串）值的错误结果码。</td></tr><tr><td>OK</td><td></td></tr><tr><td>AT+CPIN?</td><td></td></tr><tr><td>+CME ERROR: SIM not inserted</td><td></td></tr></table>

# 2.23. AT+CSCS 选择 TE 字符集

该设置命令用于把 TE 使用的字符集报给 UE，以使 UE 能够在 TE 和 UE 的字符集之间正确转换字符串。

# AT+CSCS 选择 TE 字符集

<table><tr><td>测试命令
AT+CSCS=?</td><td>响应
+CSCS: (支持的&lt;chset&gt;列表)</td></tr><tr><td></td><td>OK</td></tr><tr><td>查询命令</td><td>响应</td></tr></table>

<table><tr><td>AT+CSCS?</td><td>+CSCS: &lt;chset&gt;</td></tr><tr><td></td><td>OK</td></tr><tr><td>设置命令</td><td>响应</td></tr><tr><td>AT+CSCS=&lt;chset&gt;</td><td>OK</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>-</td></tr><tr><td>参考</td><td></td></tr><tr><td>3GPP TS 27.007</td><td></td></tr></table>

# 参数

```txt
<chset> 字符串类型。"GSM" GSM默认字符集"IRA" 国际参考字符集"UCS2" UCS2字符集
```

# 举例

```txt
AT+CSCS? //查询当前字符集。
+CSCS: "GSM" //字符集为 GSM。
OK
AT+CSCS="UCS2" //设置字符集为 UCS2。
OK
AT+CSCS?
+CSCS: "UCS2" //配置后，查询字符集为 UCS2。
OK
```

# 2.24. AT+QURCCFG 配置 URC 指示选项

该命令用于配置URC的输出端口。

<table><tr><td colspan="2">AT+QURCCFG 配置 URC 指示选项</td></tr><tr><td>测试命令
AT+QURCCFG=?</td><td>响应
+QURCCFG: "urcport",(支持的&lt;uc_port_value&gt;列表)
OK</td></tr><tr><td>设置命令</td><td>响应</td></tr><tr><td>AT+QURCCFG="urccport"[,&lt;urc_port_value&gt;]</td><td>若省略可选参数，则查询当前配置: +QURCCFG: "urccport",&lt;urc_port_value&gt; OK 若指定可选参数，则配置URC的输出端口: OK 或者 ERROR</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>该命令立即生效; 参数配置自动保存。</td></tr></table>

# 参数

```txt
<urc_port_value> 字符串类型。设置URC的输出端口。"usbat" USBAT端口"usbmodem" USB调制解调器端口"uart1" 主串口"All" 所有端口
```

# 备注

部分模块不支持参数值"all"，配置<urc_port_value>前请使用 AT+QURCCFG $\yen 7$ 查询所使用的模块是否支持参数值"all"，详情请咨询移远通信技术支持。

# 举例

```txt
AT+QURCCFG=?  
+QURCCFG: "urcport",("usbat", "usbmodem", "uart1")  
OK  
AT+QURCCFG="urcport"  
+QURCCFG: "urcport", "usbat"  
OK  
AT+QURCCFG="urcport", "usbmodem"  
OK  
AT+QURCCFG="urcport"  
+QURCCFG: "urcport", "usbmodem"  
OK 
```

# 2.25. AT+QPPPDROP 终止 PPP 连接

该命令用于终止PPP 连接。


AT+QPPPDROP 终止 PPP 连接


<table><tr><td>测试命令
AT+QPPPDROP=?</td><td>响应
+QPPPDROP: (支持的&lt;op&gt;列表)</td></tr><tr><td></td><td>OK</td></tr><tr><td>设置命令
AT+QPPPDROP[=&lt;op&gt;]</td><td>响应
OK</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>该命令立即生效;
参数配置不保存。</td></tr></table>

# 参数

<op> 

整型。断开 PPP 连接的操作。

0 断开 PPP 连接，不向对端发送 TERM REQ 帧

1 断开PPP连接并自动向对端发送 TERM REQ帧

2 通过向对端发送 TERM REQ 帧来断开 PPP 连接

# 备注

1. 该命令立即返回OK，然后执行以下步骤：

步骤1：检查PPP链路是否存在。若存在，则执行步骤 2。

步骤 2：断开 PPP 连接，从拨号端口输出 NO CARRIER。

2. 若<op>为1，则仅在存在PPP连接且拨号端口处于数据模式时向对端发送TERM REQ帧。

3. 若省略<op>，断开连接的过程与<op>设置为1时相同。

4. 部分软件版本不支持该命令，详情请咨询移远通信技术支持。

# 举例

AT+QPPPDROP //从 USB_AT 端口发送命令。

OK //从 USB_AT 端口接收结果。

//MCU 的拨号端口接收模块的 TERM REQ 帧。

7E FF 7D 23 C0 21 7D 25 7D 25 7D 20 7D 24 5C A4 7E 

NO CARRIER //PPP 连接已终止并从拨号端口输出该 URC。若设置了 ATV0，模块输出 NO CARRIER作为数字格式（3）。

# 3 串口控制命令

# 3.1. AT&C 设置 DCD 信号模式

该命令用于设置DCD信号模式，与检测远端的线路信号有关。


AT&C 设置 DCD 信号模式


<table><tr><td>执行命令
AT&amp;C[&lt;value&gt;]</td><td>响应
OK</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>该命令立即生效;
执行AT&amp;W后将保存参数配置。</td></tr><tr><td>参考
V.25ter</td><td></td></tr></table>

# 参数

<value> 整型。确定 DCD信号如何与检测到的远端线路信号相关联。

0 DCD 信号一直保持开启

1 仅检测到网络侧的载波信号时，DCD信号保持开启

# 3.2. AT&D 设置 DTR 信号模式

该命令用于设置在端口处于数据模式时，DTR 信号从低电平转变至高电平后UE 对应的状态。


AT&D 设置 DTR 信号模式


<table><tr><td>执行命令
AT&amp;D[&lt;value&gt;]</td><td>响应
OK</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>该命令立即生效；
执行AT&amp;W后将保存参数配置。</td></tr></table>

参考

V.25ter 

# 参数

<value> 整型。

0 TA 忽略DTR引脚信号变化

1 DTR由低电平上拉至高电平：保持呼叫连接并切换为命令模式

2 DTR 由低电平上拉至高电平：断开数据连接并切换为命令模式。当 DTR 处于高电平时，禁用自动应答功能

# 3.3. AT+IFC 设置串口的流控方式

该命令用于设置串口通信的流控方式。

<table><tr><td colspan="2">AT+IFC 设置串口的流控方式</td></tr><tr><td>测试命令
AT+IFC=?</td><td>响应
+IFC: (支持的&lt;dce_by_dte&gt;列表),(支持的&lt;dte_by_dce&gt;列表)
OK</td></tr><tr><td>查询命令
AT+IFC?</td><td>响应
+IFC: &lt;dce_by_dte&gt;,&lt;dte_by_dce&gt;OK</td></tr><tr><td>设置命令
AT+IFC=&lt;dce_by_dte&gt;,&lt;dte_by_dce&gt;</td><td>响应
OK
或者
ERROR</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>该命令立即生效;
执行AT&amp;W后将保存参数配置。</td></tr><tr><td>参考
V.25ter</td><td></td></tr></table>

# 参数

<dce_by_dte> 

整型。指定 TE从TA接收数据时的流控行为。

0 无

2 RTS 流控

```txt
<dtc-by_dce> 整型。指定TA从TE接收数据时的流控行为。0 无2 CTS流控
```

# 备注

1. AT+IFC的值可以用AT&F、ATZ和AT&W恢复。

2. <dce_by_dte>和<dte_by_dce>的值必须相同。

# 举例

```txt
AT+IFC=2,2 //打开硬件流控 OK  
AT+IFC? +IFC: 2,2 OK
```

# 3.4. AT+IPR 设置固定的串口通信波特率

该命令用于查询和设置串口的波特率。默认波特率值（<rate>）为115200 bps。<rate>的设置不会被AT&F 恢复。

<table><tr><td colspan="2">AT+IPR 设置固定的串口通信波特率</td></tr><tr><td rowspan="2">测试命令
AT+IPR=?</td><td>响应
+IPR: (自动检测的(rate&gt;列表), (支持固定的(rate&gt;列表)</td></tr><tr><td>OK</td></tr><tr><td rowspan="2">查询命令
AT+IPR?</td><td>响应
+IPR: &lt;rate&gt;</td></tr><tr><td>OK</td></tr><tr><td>设置命令
AT+IPR=&lt;rate&gt;</td><td>响应
OK</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>该命令立即生效;
执行AT&amp;W后将保存参数配置。</td></tr><tr><td>参考
V.25ter</td><td></td></tr></table>

# 参数

```txt
整型。每秒的波特率。单位：bps。0（自适应波特率）48009600192003840057600115200230400460800921600
```

# 备注

1. 若设置固定的波特率，请确保TE（DTE，通常为外部处理器）和TA（DCE，移远通信模块）设置了相同的波特率。

2. AT+IPR的值不可以用AT&F，ATZ和AT&W恢复。

3. 设置命令执行并返回 OK 后，波特率设置生效。

# 举例

```txt
AT+IPR=115200 //设置固定波特率为115200bps。  
OK  
AT&W //保存当前配置，模块重启后，串口通信速率仍为115200bps。  
OK  
AT+IPR?  
+IPR:115200  
OK  
AT+IPR=115200;&W //固定波特率为115200bps并保存当前配置。  
OK
```

# 4 状态控制命令

# 4.1. AT+CPAS 查询 ME 活动状态

该命令用于查询ME的活动状态。

<table><tr><td colspan="2">AT+CPAS 查询 ME 活动状态</td></tr><tr><td rowspan="2">测试命令
AT+CPAS=?</td><td>响应
+CPAS: (支持的&lt;pas&gt;列表)</td></tr><tr><td>OK</td></tr><tr><td rowspan="3">执行命令
AT+CPAS</td><td>响应
TA返回MT的活动状态:
+CPAS:&lt;pas&gt;</td></tr><tr><td>OK
或者
ERROR</td></tr><tr><td>若出现任何错误与ME相关:
+CME ERROR:&lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>-</td></tr><tr><td>参考
3GPP TS 27.007</td><td></td></tr></table>

# 参数

<table><tr><td>&lt;pas&gt;</td><td colspan="2">整型。</td></tr><tr><td></td><td>0</td><td>就绪</td></tr><tr><td></td><td>2</td><td>未知</td></tr><tr><td></td><td>3</td><td>响铃</td></tr><tr><td></td><td>4/6</td><td>呼叫进行中或保持通话</td></tr><tr><td>&lt;err&gt;</td><td colspan="2">错误码。参考第12.5章。</td></tr></table>

# 备注

部分软件版本不支持该命令，详情请咨询移远通信技术支持。

# 举例

```txt
AT+CPAS  
+CPAS: 0 //处于就绪状  
OK  
RING  
AT+CLCC  
+CLCC: 1,1,4,0,0,"15695519173",161  
OK  
AT+CPAS  
+CPAS: 3 //正在响铃。  
OK  
AT+CLCC  
+CLCC: 1,0,0,0,0,"10010",129  
OK  
AT+CPAS  
+CPAS: 4 //呼叫中。  
OK
```

# 4.2. AT+CEER 上报扩展错误

该命令用于查询扩展错误并上报上次操作失败的原因，例如：

拨打电话失败

通话失败（无论手机作为主叫或被叫）

无法通过补充业务修改呼叫

无法激活、注册、查询、停用或注销补充业务

无法附着GPRS或激活 PDP 上下文

无法去附着GPRS 或去激活 PDP 上下文

<table><tr><td colspan="2">AT+CEER 上报扩展错误</td></tr><tr><td>测试命令</td><td>响应</td></tr><tr><td>AT+CEER=?</td><td>OK</td></tr><tr><td>执行命令</td><td>响应</td></tr><tr><td>AT+CEER</td><td>+CEER: &lt;text&gt;</td></tr><tr><td></td><td>OK</td></tr><tr><td></td><td>或者</td></tr><tr><td></td><td>ERROR</td></tr><tr><td></td><td>若出现任何错误与ME相关:</td></tr><tr><td></td><td>+CME ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>-</td></tr></table>

# 参数

<table><tr><td>&lt;text&gt;</td><td>字符串类型。网络下发失败原因信息。上次拨打电话或通话失败的原因（详情参考第12.9章）。上报CS和PS域呼叫类型。原因数据是从呼叫管理事件中获取的，并在本地缓存以供此命令以后使用。</td></tr><tr><td>&lt;err&gt;</td><td>错误码。参考第12.5章。</td></tr></table>

# 4.3. AT+QCFG 扩展命令

该命令用于查询和配置UE 的多种设置。

<table><tr><td colspan="2">AT+QCFG 扩展命令</td></tr><tr><td>测试命令</td><td>响应</td></tr><tr><td>AT+QCFG=?</td><td>+QCFG: "gprsattach",(支持的&lt;attach_mode&gt;列表)</td></tr><tr><td></td><td>+QCFG: "nwscanmode",(支持的&lt;scan_mode&gt;列表)</td></tr><tr><td></td><td>+QCFG: "nwscanseq",(支持的&lt;scanseq&gt;列表)</td></tr><tr><td></td><td>+QCFG: "roamserviceex",(支持的&lt;roam_modeex&gt;列表)</td></tr><tr><td></td><td>+QCFG: "servicedomain",(支持的&lt;service&gt;列表),(支持的&lt;effect&gt;列表)</td></tr><tr><td></td><td>+QCFG: "band",(支持的&lt;bandval&gt;列表),(支持的&lt;ltebandval&gt;列表)</td></tr><tr><td></td><td>+QCFG: "urc/ri/other",(支持的(typeRl&gt;列表),(支持的&lt;pulse_duration&gt;列表),(支持的&lt;pulse_count&gt;列表)</td></tr><tr><td></td><td>+QCFG: "urcdelay",(支持的&lt;time&gt;列表)</td></tr><tr><td></td><td>+QCFG: "urc/cache",(支持的&lt;enable&gt;列表)</td></tr><tr><td></td><td>+QCFG: "usbnet",(支持的&lt;net&gt;列表)</td></tr><tr><td></td><td>+QCFG: "ppp/termframe",(支持的&lt;flag&gt;列表)</td></tr><tr><td></td><td>+QCFG: "airplanecontrol",(支持的&lt;enable&gt;列表)</td></tr><tr><td></td><td>+QCFG: "urc/ri/ring",(支持的&lt;typeRI&gt;列表),(支持的&lt;pulse_duration&gt;列表),(支持的&lt;pulse_count&gt;列表)</td></tr><tr><td></td><td>+QCFG: "risignaltype",(支持的&lt;RI_signal_type&gt;列表)</td></tr><tr><td></td><td>+QCFG: "uart2ipr",(支持的&lt;ipr&gt;列表)</td></tr><tr><td></td><td>+QCFG: "nat",(支持的&lt;nat&gt;列表)</td></tr><tr><td></td><td>+QCFG: "ims",(支持的&lt;IMS_conf&gt;列表),(支持的&lt;VoLTE_cap&gt;列表)</td></tr><tr><td></td><td>+QCFG: "fota/times",(支持的&lt;timeout&gt;列表)</td></tr><tr><td></td><td>+QCFG: "BIP",(支持的&lt;enable&gt;列表)</td></tr><tr><td></td><td>+QCFG: "sleepind/drx",(支持的&lt;enable&gt;列表)</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr></table>

# 备注

以上仅展示命令响应的示例。命令的实际响应结果由使用的模块决定。

# 4.3.1. AT+QCFG="gprsattach" 配置 GPRS 附着模式

该命令用于指定UE开机时的 GPRS附着模式。

<table><tr><td colspan="2">AT+QCFG=&quot;gprsattach&quot; 配置 GPRS 附着模式</td></tr><tr><td rowspan="4">设置命令
AT+QCFG=&quot;gprsattach&quot;[,attach_mode]</td><td>响应
若省略可选参数，则查询当前配置：
+QCFG: &quot;gprsattach&quot;,attach_mode&gt;</td></tr><tr><td>OK</td></tr><tr><td>若指定可选参数，则配置 GPRS 附着模式：
OK
或者
ERROR</td></tr><tr><td>若错误与 ME 功能相关：
+CME ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>150秒</td></tr><tr><td>特性说明</td><td>该命令重启后生效；
参数配置自动保存。</td></tr></table>

# 参数

<table><tr><td>&lt;attach_mode&gt;</td><td>整型。UE开机时的GPRS附着模式。</td></tr><tr><td></td><td>0手动附着</td></tr><tr><td></td><td>1自动附着</td></tr><tr><td>&lt;err&gt;</td><td>错误码。参考第12.5章。</td></tr></table>

# 备注

1. 该配置会影响模块支持的网络制式。例如：如果当前的网络制式中包含 LTE 网络制式，当<attach_mode>设置为 0 时，LTE 网络制式将被移除；当<attach_mode>设置为 1 时，模块将恢复LTE网络制式。

2. 部分软件版本不支持该命令，详情请咨询移远通信技术支持。

# 4.3.2. AT+QCFG="nwscanmode" 配置网络搜索模式

该命令用于指定待搜索的网络制式。

<table><tr><td colspan="2">AT+QCFG=&quot;nwscanmode&quot; 配置网络搜索模式</td></tr><tr><td rowspan="4">设置命令
AT+QCFG=&quot;nwscanmode&quot;[,&lt;scan_mode&gt;]</td><td>响应
若省略可选参数，则查询当前配置：
+QCFG: &quot;nwscanmode&quot;,&lt;scan_mode&gt;</td></tr><tr><td>OK</td></tr><tr><td>若指定可选参数，则配置网络搜索模式：
OK
或者
ERROR</td></tr><tr><td>若错误与ME功能相关：
+CME ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>150秒</td></tr><tr><td>特性说明</td><td>该命令立即生效；
参数配置自动保存。</td></tr></table>

# 参数

<table><tr><td>&lt;scan_mode&gt;</td><td>整型。网络搜索模式。</td></tr><tr><td></td><td>0 自动（LTE/WCDMA/GSM）</td></tr><tr><td></td><td>1 仅 GSM</td></tr><tr><td></td><td>2 仅 WCDMA</td></tr><tr><td>&lt;err&gt;</td><td>3 仅LTE
错误码。参考第12.5章。</td></tr></table>

# 备注

若配置的网络搜索模式与模块当前配置不符，该命令将返回错误信息。例如：当网络搜索模式为仅 LTE时，若模块服务域配置为仅限CS 域，则该命令返回错误信息。

# 4.3.3. AT+QCFG="nwscanseq" 配置网络搜索顺序

该命令用于指定网络搜索顺序。

<table><tr><td colspan="2">AT+QCFG=&quot;nwscanseq&quot; 配置网络搜索顺序</td></tr><tr><td rowspan="4">设置命令
AT+QCFG=&quot;nwscanseq&quot;[,&lt;scanseq&gt;]</td><td>响应
若省略可选参数，则查询当前配置：
+QCFG: &quot;nwscanseq&quot;,&lt;scanseq&gt;</td></tr><tr><td>OK</td></tr><tr><td>若指定可选参数，则配置网络搜索顺序：
OK
或者
ERROR</td></tr><tr><td>若错误与ME功能相关：
+CME ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>150秒</td></tr><tr><td>特性说明</td><td>该命令重启后生效；
参数配置自动保存。</td></tr></table>

# 参数

<table><tr><td>&lt;scanseq&gt;</td><td>整型。网络搜索顺序。</td></tr><tr><td></td><td>0 自动（LTE/WCDMA/GSM）</td></tr><tr><td></td><td>1 仅 GSM</td></tr><tr><td></td><td>2 仅 WCDMA</td></tr><tr><td></td><td>3 仅 LTE</td></tr><tr><td></td><td>4 GSM/WCDMA/LTE</td></tr><tr><td></td><td>5 WCDMA/GSM/LTE</td></tr><tr><td></td><td>6 LTE/WCDMA</td></tr><tr><td></td><td>7 LTE/GSM</td></tr><tr><td></td><td>8 WCDMA/LTE</td></tr><tr><td>9</td><td>WCDMA/GSM</td></tr><tr><td>10</td><td>GSM/LTE</td></tr><tr><td>11</td><td>GSM/WCDMA</td></tr><tr><td>12</td><td>LTE/WCDMA/GSM</td></tr><tr><td colspan="2">错误码。参考第12.5章。</td></tr></table>

# 备注

1. 若网络搜索模式改变，该命令立即生效；否则该命令仅在模块重启后生效。

2. 若网络搜索模式与模块当前配置不符，该命令将返回错误信息。例如：当网络搜索模式为仅 LTE 时，若模块服务域配置为仅限CS 域，则该命令返回错误信息。

3. 部分软件版本不支持该命令，详情请咨询移远通信技术支持。

# 4.3.4. AT+QCFG $| =$ "roamserviceex" 配置漫游状态下的相关功能

该命令用于配置漫游状态下的相关功能。

<table><tr><td colspan="2">AT+QCFG=&quot;roamserviceex&quot; 配置漫游状态下的相关功能</td></tr><tr><td rowspan="5">设置命令
AT+QCFG=&quot;roamserviceex&quot;[,&lt;roam_modeex&gt;]</td><td>响应
若省略可选参数，则查询当前配置：
+QCFG: &quot;roamserviceex&quot;,&lt;roam_modeex&gt;</td></tr><tr><td>OK</td></tr><tr><td>若指定可选参数，则配置漫游状态下的相关功能：</td></tr><tr><td>OK
或者
ERROR</td></tr><tr><td>若错误与ME功能相关：
+CME ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>150秒</td></tr><tr><td>特性说明</td><td>该命令重启生效；
参数配置自动保存。</td></tr></table>

# 参数

<table><tr><td>&lt;roam_modeex&gt;</td><td colspan="2">整型。漫游工作模式，范围0~3，默认值：0，每个bit位设置为1时相应功能使能。</td></tr><tr><td></td><td>0</td><td>正常工作模式，无限制服务</td></tr><tr><td></td><td>Bit 1</td><td>在漫游模式下禁用网卡拨号上网功能</td></tr><tr><td></td><td>Bit 2</td><td>在漫游模式下禁用语音通话功能</td></tr></table>

<table><tr><td>&lt;err&gt;</td><td>上述几种上报可以随意组合。错误码。参考第12.5章。</td></tr></table>

# 备注

1. 当<roam_modeex>的值为 3时，表示Bit 1和Bit 2 同时被设置为1，即在漫游模式下同时禁用网卡拨号上网功能和语音通话功能。

2. 部分软件版本不支持该命令，详情请咨询移远通信技术支持。

# 4.3.5. AT+QCFG="servicedomain" 配置服务域

该命令用于指定已注册的服务域。

<table><tr><td colspan="2">AT+QCFG=&quot;servicedomain&quot; 配置服务域</td></tr><tr><td>设置命令
AT+QCFG=&quot;servicedomain&quot;[,service
&gt;,[,effect&gt;]</td><td>响应
若省略可选参数，则查询当前配置：
+QCFG: &quot;servicedomain&quot;,service&gt;,effect&gt;OK
若指定任意可选参数，则配置 UE 的服务域：
OK
或者
ERROR
若错误与 ME 功能相关：
+CME ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>150秒</td></tr><tr><td>特性说明</td><td>该命令立即生效；
参数配置自动保存。</td></tr></table>

# 参数

<table><tr><td>&lt;service&gt;</td><td colspan="2">整型。UE的服务域。</td></tr><tr><td></td><td>0</td><td>仅限CS域</td></tr><tr><td></td><td>1</td><td>仅限PS域</td></tr><tr><td></td><td>2</td><td>CS域和PS域共存</td></tr><tr><td>-effect&gt;</td><td colspan="2">整型。命令生效方式。</td></tr><tr><td></td><td>0</td><td>UE重启后生效（暂不支持）</td></tr><tr><td></td><td>1</td><td>立即生效</td></tr><tr><td>&lt;err&gt;</td><td colspan="2">错误码。参考第12.5章。</td></tr></table>

# 备注

1. 该配置会影响模块支持的网络制式。例如：如果当前的网络制式中包含 LTE 网络制式，当模块的服务域设置为仅限 CS 域时，LTE 网络制式将被移除；当模块的服务域设置为“仅限 PS 域”或“CS域和PS 域共存”时，模块将恢复LTE网络制式。

2. 部分软件版本不支持该命令，详情请咨询移远通信技术支持。

# 4.3.6. AT+QCFG="band" 配置频段

该命令用于指定UE优先搜索的频段。

<table><tr><td colspan="2">AT+QCFG=&quot;band&quot; 配置频段</td></tr><tr><td>设置命令
AT+QCFG=&quot;band&quot;[,bandval&gt;,ltebandval&gt;]</td><td>响应
若省略可选参数，则查询当前配置：
+QCFG: &quot;band&quot;,bandval&gt;,ltebandval&gt;OK
若指定可选参数，则配置优先搜索的频段：
OK
或者
ERROR
若错误与ME功能相关：
+CME ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>150秒</td></tr><tr><td>特性说明</td><td>该命令立即生效；
参数配置自动保存。</td></tr></table>

# 参数

<table><tr><td>&lt;bandval&gt;</td><td colspan="2">十六进制数字。该值指定 GSM 和 WCDMA 的频段。若设置为 0,清除当前频段,重置为默认值。例如: 00000013 = 00000001 (GSM900) + 00000002 (GSM1800) + 00000010 (WCDMA 2100)。</td></tr><tr><td></td><td>00000000</td><td>不改变</td></tr><tr><td></td><td>00000001</td><td>GSM900</td></tr><tr><td></td><td>00000002</td><td>GSM1800</td></tr><tr><td></td><td>00000010</td><td>WCDMA 2100</td></tr><tr><td></td><td>00000020</td><td>WCDMA 1900</td></tr><tr><td></td><td>00000040</td><td>WCDMA 850</td></tr><tr><td></td><td>00000080</td><td>WCDMA 900</td></tr><tr><td></td><td>0000FFFF</td><td>全频段</td></tr><tr><td>&lt;ltebandval&gt;</td><td colspan="2">十六进制数字。该值指定 LTE 的频段。若设置为 0,清除当前频段,重置为默认值。例</td></tr></table>

<table><tr><td colspan="2">如: 0x15 = 0x1 (LTE B1) + 0x4 (LTE B3) + 0x10 (LTE B5)。</td></tr><tr><td>0x1 (CM_BAND_CONF_LTE_EUTRAN_BAND1)</td><td>LTE B1</td></tr><tr><td>0x2 (CM_BAND_CONF_LTE_EUTRAN_BAND2)</td><td>LTE B2</td></tr><tr><td>0x4 (CM_BAND_CONF_LTE_EUTRAN_BAND3)</td><td>LTE B3</td></tr><tr><td>0x8 (CM_BAND_CONF_LTE_EUTRAN_BAND4)</td><td>LTE B4</td></tr><tr><td>0x10 (CM_BAND_CONF_LTE_EUTRAN_BAND5)</td><td>LTE B5</td></tr><tr><td>0x40 (CM_BAND_CONF_LTE_EUTRAN_BAND7)</td><td>LTE B7</td></tr><tr><td>0x80 (CM_BAND_CONF_LTE_EUTRAN_BAND8)</td><td>LTE B8</td></tr><tr><td>0x80000 (CM_BAND_CONF_LTE_EUTRAN_BAND20)</td><td>LTE B20</td></tr><tr><td>0x8000000 (CM_BAND_CONF_LTE_EUTRAN_BAND28)</td><td>LTE B28</td></tr><tr><td>0x40000000 (CM_BAND_CONF_LTE_EUTRAN_BAND31)</td><td>LTE B31</td></tr><tr><td>0x20000000 (CM_BAND_CONF_LTE_EUTRAN_BAND34)</td><td>LTE B34</td></tr><tr><td>0x2000000000 (CM_BAND_CONF_LTE_EUTRAN_BAND38)</td><td>LTE B38</td></tr><tr><td>0x4000000000 (CM_BAND_CONF_LTE_EUTRAN_BAND39)</td><td>LTE B39</td></tr><tr><td>0x8000000000 (CM_BAND_CONF_LTE_EUTRAN_BAND40)</td><td>LTE B40</td></tr><tr><td>0x10000000000 (CM_BAND_CONF_LTE_EUTRAN_BAND41)</td><td>LTE B41</td></tr><tr><td>0x20000000000000000 (CM_BAND_CONF_LTE_EUTRAN_BAND66)</td><td>LTE B66</td></tr><tr><td>0x80000000000000000 (CM_BAND_CONF_LTE_EUTRAN_BAND72)</td><td>LTE B72</td></tr><tr><td>0x0 (CM_BAND_CONF_ANY)</td><td>全频段</td></tr><tr><td>&lt;err&gt;</td><td>错误码。参考第12.5章。</td></tr></table>

# 备注

若模块不支持当前设置的频段，该命令返回错误信息。

# 4.3.7. AT+QCFG="urc/ri/other" 设置其他 URC 上报时的 RI 行为

该命令用于设置其他 URC 上报时的 RI（振铃指示器）行为。

# AT+QCFG="urc/ri/other" 设置其他 URC 上报时的 RI 行为

设置命令

AT+QCFG="urc/ri/other"[,<typeRI>[,< pulse_duration>[,<pulse_count>]]] 

响应

若省略可选参数，则查询当前配置：

+QCFG:"urc/ri/other",<typeRI>,<pulse_duration>,<pulse_ count> 

若指定任意可选参数，则配置其他URC 上报时的RI行为：

或者

ERROR 

若错误与ME 功能相关：

<table><tr><td></td><td>+CME ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>该命令立即生效；
参数配置自动保存。</td></tr></table>

# 参数

<table><tr><td>&lt;typeRI&gt;</td><td>字符串类型。URC上报时的RI行为。</td></tr><tr><td></td><td>&quot;off&quot;无变化，RI保持关闭状态</td></tr><tr><td></td><td>&quot;pulse&quot;脉冲，脉冲宽度由&lt;pulse_duration&gt;指定</td></tr><tr><td>&lt;pulse_duration&gt;</td><td>整型。脉冲宽度。仅当&lt;typeRI&gt;配置为&quot;pulse&quot;时有效。范围：5~2000；默认值：120；单位：毫秒。</td></tr><tr><td>&lt;pulse_count&gt;</td><td>整型。脉冲个数。仅当&lt;typeRI&gt;配置为&quot;pulse&quot;时有效。相邻两个脉冲之间的时间间隔为&lt;pulse_duration&gt;。范围：1~5；默认值：1；单位：秒。</td></tr><tr><td>&lt;err&gt;</td><td>错误码。参考第12.5章。</td></tr></table>

# 4.3.8. AT+QCFG="urcdelay" 设置 URC 延迟时间

该命令用于设置自RI脉冲开始时起的 URC延迟时间。

<table><tr><td colspan="2">AT+QCFG=&quot;urcdelay&quot; 设置 URC 延迟时间</td></tr><tr><td rowspan="5">设置命令
AT+QCFG=&quot;urcdelay&quot;[,time&gt;]</td><td>响应
若省略可选参数，则查询当前配置：
+QCFG: &quot;urcdelay&quot;,time&gt;</td></tr><tr><td>OK</td></tr><tr><td>若指定可选参数，则设置 URC 输出时间：
OK</td></tr><tr><td>或者
ERROR</td></tr><tr><td>若错误与 ME 功能相关：
+CME ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>该命令立即生效；
参数配置自动保存。</td></tr></table>

# 参数

<table><tr><td>&lt;time&gt;</td><td>整型。自RI脉冲开始时起的URC延迟时间。范围：详见备注；默认值：0（表示无延迟）；单位：毫秒。</td></tr><tr><td>&lt;err&gt;</td><td>错误码。参考第12.5章。</td></tr></table>

# 备注

1. 针对<time>的取值范围，不同模块支持的情况存在差异。例如：对于EC200A 系列和EG950A 系列模块，<time>的取值范围为 0~10000；对于 EC200M-CN、EG810M 系列、EC600K-CN、EC800K-CN、EG800K 系列、EG600AK-CN 和 EG800AK 系列模块，<time>的取值范围为 0~100000。具体取值范围情况，以实际查询为准。

2. 部分软件版本不支持该命令，详情请咨询移远通信技术支持。

# 4.3.9. AT+QCFG="urc/cache" 打开/关闭 URC 缓存

该命令用于打开或关闭URC 缓存功能。

<table><tr><td colspan="2">AT+QCFG=&quot;urc/cache&quot; 打开/关闭 URC 缓存</td></tr><tr><td rowspan="4">设置命令
AT+QCFG=&quot;urc/cache&quot;[,,&lt;enable&gt;]</td><td>响应
若省略可选参数，则查询当前配置：
+QCFG: &quot;urc/cache&quot;,&lt;enable&gt;</td></tr><tr><td>OK</td></tr><tr><td>若指定可选参数，则打开或关闭 URC 缓存功能：
OK
或者
ERROR</td></tr><tr><td>若错误与 ME 功能相关：
+CME ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>该命令立即生效；
参数配置自动保存。</td></tr></table>

# 参数

<table><tr><td>&lt;enable&gt;</td><td>整型。</td></tr><tr><td></td><td>0 关闭 URC 缓存</td></tr><tr><td></td><td>1 打开 URC 缓存</td></tr><tr><td>&lt;err&gt;</td><td>错误码。参考第 12.5 章。</td></tr></table>

# 备注

部分软件版本不支持该命令，详情请咨询移远通信技术支持。

# 举例

```txt
AT+QCFG="urc/cache"  
+QCFG: "urc/cache",0 //URC缓存功能关闭。  
OK  
AT+QCFG="urc/cache",1 //打开URC缓存。  
OK  
AT+QCFG="urc/cache"  
+QCFG: "urc/cache",1  
OK  
//呼叫并发送2条信息至模块。  
AT+QCFG="urc/cache",0 //关闭URC缓存。  
OK  
RING //输出缓存的URC。  
NO CARRIER //输出缓存的URC。  
+CMTI: "ME",0 //输出缓存的URC。  
+CMTI: "ME",1 //输出缓存的URC。  
AT+QCFG="urc/cache"  
+QCFG: "urc/cache",0 //URC缓存功能关闭。  
OK
```

# 4.3.10. AT+QCFG="usbnet" 配置网卡接口

该命令用于配置网卡接口。

<table><tr><td colspan="2">AT+QCFG="usbnet" 配置网卡接口</td></tr><tr><td>设置命令
AT+QCFG="usbnet"[,&lt;net&gt;]</td><td>响应
若省略可选参数，则查询当前配置：
+QCFG: "usbnet",&lt;net&gt;</td></tr><tr><td></td><td>OK</td></tr><tr><td></td><td>若指定可选参数,则配置网卡接口协议:OK或者ERROR若错误与 ME 功能相关:+CME ERROR::</td></tr><tr><td>最大响应时间</td><td>300 毫秒</td></tr><tr><td>特性说明</td><td>该命令重启后生效;参数配置自动保存。</td></tr></table>

# 参数

<net> 整型。网络接口使用的协议。

1 ECM 接口协议

3 RNDIS 接口协议

<err> 错误码。参考第12.5 章。

# 4.3.11. AT+QCFG="ppp/termframe" 启用/禁用 PPP TERM 帧发送功能

该命令用于启用或禁用模块自行挂断PPP 时的 PPP TERM帧发送功能。

<table><tr><td colspan="2">AT+QCFG=&quot;ppp/termframe&quot; 启用/禁用 PPP TERM 帧发送功能</td></tr><tr><td rowspan="4">设置命令
AT+QCFG=&quot;ppp/termframe&quot;[,&lt;flag&gt;]</td><td>响应
若省略可选参数，则查询当前配置：
+QCFG: &quot;ppp/termframe&quot;,&lt;flag&gt;</td></tr><tr><td>OK</td></tr><tr><td>若指定可选参数，则启用或禁用 PPP TERM 帧发送功能：
OK
或者
ERROR</td></tr><tr><td>若错误与 ME 功能相关：
+CME ERROR:&lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>该命令重启后生效；
参数配置自动保存。</td></tr></table>

# 参数

<flag> 整型。启用或禁用模块自行挂断 PPP 时的 PPP TERM帧发送功能。

0 禁用

1 启用

<err> 错误码。参考第 12.5 章。

# 备注

1. 若通过 AT+QPPPDROP 挂断带有 TERM 帧的 PPP，无论<flag>设置为 0 或 1，模块都将发送 TERM帧至 MCU。

2. 部分软件版本不支持该命令，详情请咨询移远通信技术支持。

# 举例

```txt
AT+QCFG="ppp/termframe",1 OK  
AT+QCFG="ppp/termframe" +QCFG:"ppp/termframe",1 OK 
```

# 4.3.12. AT+QCFG="airplanecontrol" 启用/禁用通过 W_DISABLE#控制飞行模式

该命令用于启用或禁用通过 W_DISABLE#控制飞行模式。

<table><tr><td colspan="2">AT+QCFG=&quot;airplanecontrol&quot;启用/禁用通过W_DISABLE#控制飞行模式</td></tr><tr><td>设置命令</td><td>响应</td></tr><tr><td>AT+QCFG=&quot;airplanecontrol&quot;[,,&lt;enable&gt;]</td><td>若省略可选参数，则查询当前配置：+QCFG: &quot;airplanecontrol&quot;,,&lt;enable&gt;,,&lt;status&gt;OK</td></tr><tr><td></td><td>若指定可选参数，则配置是否启用通过W_DISABLE#引脚控制飞行模式：OK或者ERROR</td></tr><tr><td></td><td>若错误与ME功能相关：+CME ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr></table>

特性说明

该命令立即生效；

参数配置自动保存。

# 参数

<enable> 

整型。启用或禁用通过W_DISABLE#引脚控制飞行模式。

0 禁用通过W_DISABLE#引脚控制飞行模式

1 启用通过W_DISABLE#引脚控制飞行模式。当W_DISABLE#引脚处于激活状态时，模块进入飞行模式；当W_DISABLE#引脚处于未激活状态时，模块退出飞行模式。当W_DISABLE#引脚处于激活状态时，禁止通过AT+CFUN=1使模块退出飞行模式。当W_DISABLE# 引脚状态改变时，会上报URC +QIND: airplanestatus,<status>整型。

<status> 

0 退出飞行模式

1 进入飞行模式

<err> 

错误码。参考第12.5章。

# 备注

1. W_DISABLE#引脚默认为拉高状态，可通过拉低电平激活该引脚。

2. 关于 W_DISABLE#引脚的更多信息，可参考相应模块的硬件设计手册。

3. 部分软件版本不支持该命令，详情请咨询移远通信技术支持。

# 举例

```txt
AT+QCFG="airplanecontrol"  
+QCFG: "airplanecontrol",0,0 //禁用通过W_DISABLE#引脚控制飞行模式。  
OK  
//激活W_DISABLE#引脚  
AT+QCFG="airplanecontrol",1 //启用通过W_DISABLE#引脚控制飞行模式。  
OK  
+QIND: airplanestatus,1 //由于W_DISABLE#引脚被激活，进入飞行模式。  
AT+CFUN?  
+CFUN:4 //处于飞行模式。  
OK  
//去激活W_DISABLE#引脚  
+QIND: airplanestatus,0 //退出飞行模式。  
AT+CFUN?  
+CFUN:1 //处于正常模式。
```

<table><tr><td colspan="2">OK</td></tr><tr><td colspan="2">//重启 modem</td></tr><tr><td colspan="2">AT+QCFG=&quot;airplanecontrol&quot;</td></tr><tr><td>+QCFG: &quot;ariplanecontrol&quot;,1,0</td><td>//设置重启后生效。</td></tr><tr><td colspan="2">OK</td></tr><tr><td colspan="2">//激活 W_DISABLE#引脚</td></tr><tr><td>+QIND: airplanestatus,1</td><td>//进入飞行模式。</td></tr><tr><td colspan="2">AT+CFUN?</td></tr><tr><td>+CFUN: 4</td><td>//处于飞行模式。</td></tr><tr><td colspan="2">OK</td></tr></table>

# 4.3.13. AT+QCFG="urc/ri/ring" 设置来电 URC 上报时的 RI 行为

该命令用于设置来电 URC 上报时的 RI（振铃指示器）行为。

<table><tr><td colspan="2">AT+QCFG=&quot;urc/ri/ring&quot; 设置来电 URC上报时的 RI行为</td></tr><tr><td rowspan="3">设置命令
AT+QCFG=&quot;urc/ri/ring&quot;[,&lt;typeRI&gt;[,&lt;pulse_duration&gt;[,&lt;pulse_count&gt;]]</td><td>响应
若省略可选参数，则查询当前配置：
+QCFG:&quot;urc/ri/ring&quot;,&quot;typeRI&quot;,&quot;pulse_duration&quot;,&lt;pulse_count&gt;</td></tr><tr><td>OK
若指定任意可选参数，则设置来电URC上报时的RI行为：
OK
或者
ERROR</td></tr><tr><td>若错误与ME功能相关：
+CME ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>该命令立即生效；
参数配置自动保存。</td></tr></table>

# 参数

<typeRI> 字符串类型。来电URC 上报时的 RI行为。

"off" 无变化，RI保持关闭状态

<table><tr><td>&lt;pulse_duration&gt;</td><td>&quot;pulse&quot; 脉冲，脉冲宽度由&lt;pulse_duration&gt;指定整型。脉冲宽度。仅当(typeRI)设置为&quot;pulse&quot;时有效。如无需该参数，可设置为空。范围：5~2000；默认值：120；单位：毫秒。&lt;/pulse_count&gt; 整型。脉冲个数。仅当(typeRI)设置为&quot;pulse&quot;时有效。相邻两个脉冲之间的时间间隔为&lt;pulse_duration&gt;。范围：1~5；默认值：1。&lt;/err&gt; 错误码。参考第12.5章。&lt;/pulse_count&gt; 整型。脉冲宽度。仅当(typeRI)设置为&quot;pulse&quot;时有效。如无需该参数，可设置为空。&lt;/pulse_count&gt; 整型。脉冲个数。仅当(typeRI)设置为&quot;pulse&quot;时有效。相邻两个脉冲之间的时间间隔为&lt;pulse_count&gt;。范围：1~5；默认值：1。&lt;/pulse_count&gt; 整型。脉冲宽度。仅当(typeRI)设置为&quot;pulse&quot;时有效。如无需该参数，可设置为空。&lt;/pulse_count&gt; 整型。脉冲宽度。仅当(typeRI)设置为&quot;pulse&quot;时有效。如无需该参数，可设置为空。&lt;/pulse_count&gt; 整型。脉冲宽度。仅当(typeRI)设置为&quot;pulse&quot;时有效。如无需该参数，可设置为空。&lt;/pulse_count&gt; 整型。脉冲宽度。仅当(typeRI)设置为&quot;pulse&quot;时有效。如无需该参数，可在指定的范围内，可设置为&quot;pulse_count&quot;。范围：1~5；默认值：1。&lt;/err&gt; 错误码。参考第12.5章。&lt;/pulse_count&gt;</td></tr></table>

# 备注

部分软件版本不支持该命令，详情请咨询移远通信技术支持。

# 4.3.14. AT+QCFG $| =$ "risignaltype" RI 信号输出载体

该命令用于指定RI（振铃指示器）信号输出载体。

<table><tr><td colspan="2">AT+QCFG=&quot;risignalty&quot; RI信号输出载体</td></tr><tr><td rowspan="4">设置命令
AT+QCFG=&quot;risignalty&quot;[,&lt;RI_signal_type&gt;]</td><td>响应
若省略可选参数，则查询当前配置：
+QCFG: &quot;risignalty&quot;,&lt;RI_signal_type&gt;</td></tr><tr><td>OK</td></tr><tr><td>若指定可选参数，则配置RI信号输出载体：
OK
或者
ERROR</td></tr><tr><td>若错误与ME功能相关：
+CME ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>该命令立即生效；
参数配置自动保存。</td></tr></table>

# 参数

<table><tr><td>&lt;RI_signal_type&gt;</td><td colspan="2">字符串类型。RI信号输出载体。</td></tr><tr><td></td><td>&quot;respective&quot;</td><td>振铃指示输出端口。</td></tr><tr><td></td><td></td><td>例如：若当前使用UART口，RI引脚会同时产生振铃跳变；若使用其他USB端口，RI引脚不会有实际电平变化；若URC在不支持振铃指示的USB AT端口输出，则没有振铃指示。</td></tr><tr><td></td><td></td><td>AT+QURCCFG=&quot;urcport&quot;可以获取显示URC的输出端口</td></tr></table>

<table><tr><td>&lt;err&gt;</td><td>&quot;physical&quot; 无论在哪个端口上报 URC，RI 引脚都会发生振铃跳变
错误码。参考第12.5章。</td></tr></table>

# 备注

部分软件版本不支持该命令，详情请咨询移远通信技术支持。

# 举例

```txt
AT+QCFG="risignalty"  
+QCFG: "risignalty", "respective"  
OK  
AT+QCFG="risignalty", "physical"  
OK  
AT+QCFG="risignalty"  
+QCFG: "risignalty", "physical"  
OK 
```

# 4.3.15. AT+QCFG=''uart2ipr'' 配置波特率

该命令用于配置UART2的波特率。

<table><tr><td colspan="2">AT+QCFG=&quot;uart2ipr&quot; 配置波特率</td></tr><tr><td>设置命令
AT+QCFG=&quot;uart2ipr&quot;[,</td><td></td></tr><tr><td>响应
若省略可选参数，则查询当前配置：
+QCFG: &quot;uart2ipr&quot;,</td><td></td></tr><tr><td>OK
若指定可选参数，则配置 UART2 的波特率：
OK
或者
ERROR
若错误与 ME 功能相关：
+CME ERROR:</td><td></td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>该命令重启后生效；
参数配置自动保存。</td></tr></table>

# 参数

```txt
整型。UART2的波特率。48009600192003840057600115200230400460800921600错误码。参考第12.5章。
```

# 备注

部分软件版本不支持该命令，详情请咨询移远通信技术支持。

# 4.3.16. AT+QCFG="nat" 配置网卡工作模式

该命令用于配置网卡工作模式。

```txt
AT+QCFG="nat" 配置网卡工作模式  
设置命令 AT+QCFG="nat"[,<nat>] 响应 若省略可选参数，则查询当前配置： +QCFG: "nat",<nat> OK 若指定可选参数，则配置网卡工作模式： OK 或者 ERROR 若错误与ME功能相关： +CME ERROR: <err>  
最大响应时间 300毫秒  
特性说明 该命令重启后生效； 参数配置自动保存。
```

# 参数

```txt
<nat> 整型。网卡的工作模式。0 路由模式1 网卡模式<err> 错误码。参考第12.5章
```

# 举例

```javascript
AT+QCFG="nat",1 //配置当前网卡工作模式为网卡模式 OK
```

# 4.3.17. AT+QCFG="ims" 配置 IMS 功能

该命令用于配置IMS功能。

<table><tr><td colspan="2">AT+QCFG=&quot;ims&quot; 配置 IMS 功能</td></tr><tr><td rowspan="6">设置命令
AT+QCFG=&quot;ims&quot;[,&lt;IMS_conf&gt;]</td><td>响应
若省略可选参数，则查询当前配置：
+QCFG: &quot;ims&quot;,&lt;IMS_conf&gt;,&lt;VoLTE_cap&gt;</td></tr><tr><td>OK</td></tr><tr><td>若指定可选参数，则配置 IMS 功能：
OK</td></tr><tr><td>或者</td></tr><tr><td>ERROR</td></tr><tr><td>若错误与 ME 功能相关：
+CME ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>该命令重启后生效；
参数配置自动保存。</td></tr></table>

# 参数

```txt
<IMS_conf> 整型。IMS功能配置。0 不配置1 开启IMS功能2 关闭IMS功能整型。是否支持VoLTE。0 不支持
```

# 1 支持

<err> 错误码。参考第12.5 章。

# 备注

1. 针对<IMS_conf>的取值范围，不同模块支持的情况存在差异。例如：对于 EC200A 系列和EG950A系列模块，<IMS_conf>的取值范围为 1~2；对于 EC200M-CN、EG810M 系列、EC600K-CN、EC800K-CN、EG800K 系列、EG600AK-CN 和 EG800AK 系列模块，<IMS_conf>的取值范围为 0~2。具体取值情况，以实际查询为准。

2. 部分软件版本不支持该命令，详情请咨询移远通信技术支持。

# 举例

```javascript
AT+QCFG="ims",1 //开启 IMS 功能 OK
```

# 4.3.18. AT+QCFG $| =$ "fota/times" 配置 HTTP 方式 FOTA 下载的连接超时时间

该命令用于配置HTTP方式 FOTA 下载的连接超时时间。

<table><tr><td colspan="2">AT+QCFG=&quot;fota/times&quot; 配置 HTTP 方式 FOTA 下载的连接超时时间</td></tr><tr><td rowspan="5">设置命令
AT+QCFG=&quot;fota/times&quot;[,timeout&gt;]</td><td>响应
若省略可选参数，则查询当前配置：
+QCFG:&quot;fota/times&quot;,timeout&gt;</td></tr><tr><td>OK</td></tr><tr><td>若指定任意可选参数，则配置 HTTP 方式 FOTA 下载的连接超时时间：
OK</td></tr><tr><td>或者
ERROR</td></tr><tr><td>若错误与 ME 功能相关：
+CME ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>该命令立即生效；
参数配置不保存。</td></tr></table>

# 参数

<table><tr><td>&lt;timeout&gt;</td><td>整型。HTTP 方式 FOTA 下载的连接超时时间。范围：10~180；默认值：60；单位：秒。</td></tr><tr><td>&lt;err&gt;</td><td>错误码。详情参考第12.5章。</td></tr></table>

# 备注

部分软件版本不支持该命令，详情请咨询移远通信技术支持。

# 4.3.19. AT+QCFG="BIP" 配置 BIP 功能

该命令用于配置BIP 功能。

<table><tr><td colspan="2">AT+QCFG=&quot;BIP&quot; 配置BIP功能</td></tr><tr><td rowspan="4">设置命令
AT+QCFG=&quot;BIP&quot;[,,&lt;enable&gt;]</td><td>响应
若省略可选参数，则查询当前配置：
+QCFG: &quot;BIP&quot;,&lt;enable&gt;</td></tr><tr><td>OK</td></tr><tr><td>若指定可选参数，则配置BIP功能：
OK
或者
ERROR</td></tr><tr><td>若错误与ME功能相关：
+CME ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>该命令重启后生效；
参数配置自动保存。</td></tr></table>

# 参数

<table><tr><td>&lt;enable&gt;</td><td>整型。BIP功能配置。</td></tr><tr><td></td><td>0 禁用BIP功能</td></tr><tr><td></td><td>1 启用BIP功能</td></tr><tr><td>&lt;err&gt;</td><td>错误码。详情参考第12.5章。</td></tr></table>

# 备注

部分软件版本不支持该命令，详情请咨询移远通信技术支持。

# 4.3.20. AT+QCFG="sleepind/drx" 设置 SLEEP IND 引脚是否受 DRX 休眠影响

该命令用于设置 SLEEP IND 引脚是否受 DRX 休眠影响。

<table><tr><td colspan="2">AT+QCFG=&quot;sleepind/drx&quot; 设置 SLEEP IND 引脚是否受 DRX 休眠影响</td></tr><tr><td>设置命令
AT+QCFG=&quot;sleepind/drx&quot;[,,&lt;enable&gt;]</td><td>响应
若省略可选参数，则查询当前配置：
+QCFG: &quot;sleepind/drx&quot;,&lt;enable&gt;</td></tr><tr><td></td><td>OK</td></tr><tr><td></td><td>若指定可选参数，则设置 SLEEP IND 引脚是否受 DRX 休眠影响：
OK</td></tr><tr><td></td><td>或者
ERROR</td></tr><tr><td></td><td>若错误与 ME 功能相关：
+CME ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>120秒</td></tr><tr><td>特性说明</td><td>该命令立即生效；
参数配置不保存。</td></tr></table>

# 参数

```txt
<enable> 整型。功能开关。0 关闭，SLEEP IND 引脚状态不受 DRX 周期跳变影响1 开启，SLEEP IND 引脚会随 DRX 周期瞬间唤醒而发生状态跳变错误码。详情参考第 12.5 章。
```

# 备注

1. 模块是否支持该功能取决于是否存在相关硬件引脚，详情参见各模块的硬件设计手册。

2. 部分软件版本不支持该命令，详情请咨询移远通信技术支持。

# 4.4. AT+QINDCFG 控制 URC 上报

该命令用于控制URC上报。

<table><tr><td colspan="2">AT+QINDCFG 控制 URC 上报</td></tr><tr><td>测试命令
AT+QINDCFG=?</td><td>响应
+QINDCFG: (支持的&lt;urctype&gt;列表), (支持的&lt;enable&gt;列表), (支持的&lt;savetonvram&gt;列表)
OK</td></tr><tr><td>设置命令
AT+QINDCFG=&lt;urctype&gt;[,&lt;enable&gt;[,&lt;savetonvram&gt;]</td><td>响应
若省略可选参数, 则查询当前配置:
+QINDCFG: &lt;urctype&gt;,&lt;enable&gt;
OK
若指定可选参数, 则配置 URC 上报:
OK
或者
ERROR
若错误与 ME 功能相关:
+CME ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>该命令立即生效;
参数配置是否保存取决于&lt;savetonvram&gt;。</td></tr></table>

# 参数

<table><tr><td>&lt;urctype&gt;</td><td colspan="2">字符串类型。URC类型。</td></tr><tr><td></td><td>&quot;all&quot;</td><td>是否上报所有类型的URC。默认打开</td></tr><tr><td></td><td>&quot;csq&quot;</td><td>信号强度和信道误码率变化指示（类似AT+CSQ）。默认关闭。若配置为打开，将上报URC: +QIND:&quot;csq&quot;,&lt;rssi&gt;,&lt;ber&gt;</td></tr><tr><td></td><td>&quot;datastatus&quot;</td><td>数据服务状态指示。默认关闭。若配置为打开，将上报URC: +QIND:&quot;datastatus&quot;,&lt;suspended&gt;,&lt;reason&gt;</td></tr><tr><td></td><td></td><td>&lt;reason&gt;是整型。取值如下:0 SUSPEND_NO_CAUSE1 SUSPEND_BY_RAUATTACH2 SUSPEND_BY_LAU3 SUSPEND_BY_TAU4 SUSPEND_BY_CS_SERVICE5 SUSPEND_BY_DS_OPERATION</td></tr></table>

<table><tr><td rowspan="4">&quot;mode&quot;</td><td>6 SUSPEND_BY_POWERUP</td></tr><tr><td>网络主模式和子模式指示。默认关闭。若配置为打开，将上报URC: ^MODE:&lt;main_mode&gt;,&lt;sub&gt;sub_mode&gt;</td></tr><tr><td>&lt;main_mode&gt;是整型。取值如下: 0 SYSINFO_SYSTEMO_MODE_NO_SERVICE 1 SYSINFO_SYSTEMO_MODE_RESERVED_1 2 SYSINFO_SYSTEMO_MODE_RESERVED_2 3 SYSINFO_SYSTEMO_MODE_GSM_GPRS 5 SYSINFO_SYSTEMO_MODE_WCDMA 17 SYSINFO_SYSTEMO_MODE_LTE</td></tr><tr><td>&lt;sub&gt;sub_mode&gt;是整型。取值如下: 0 SYSINFO_SYSTEMO_SUBMODE_NO_SERVICE 1 SYSINFO_SYSTEMO_SUBMODE_GSM 3 SYSINFO_SYSTEMO_SUBMODE_GSM_EGPRS 5 SYSINFO_SYSTEMO_SUBMODE_UTRAN_HSDPA 6 SYSINFO_SYSTEMO_SUBMODE_UTRAN_HSUPA 7 SYSINFO_SYSTEMO_SUBMODE_UTRAN_HSPA 8 SYSINFO_SYSTEMO_SUBMODE_UTRAN 17 SYSINFO_SYSTEMO_SUBMODE_EUTRAN</td></tr><tr><td>&quot;smsfull&quot;</td><td>短消息存储已满指示。默认关闭。若配置为打开，将上报URC: +QIND:&quot;smsfull&quot;,&lt;storage&gt;</td></tr><tr><td>&quot;smsincoming&quot;</td><td>新消息指示。默认打开。相关URC为: +CMTI、+CMT、+CDS</td></tr><tr><td rowspan="12">&quot;act&quot;</td><td>网络制式变化。默认关闭。如果配置为打开，则将上报URC: +QIND:&quot;act&quot;,&lt;actvalue&gt;</td></tr><tr><td>&lt;actvalue&gt;是字符串类型。取值如下: &quot;GSM&quot;</td></tr><tr><td>&quot;EGPRS&quot;</td></tr><tr><td>&quot;WCDMA&quot;</td></tr><tr><td>&quot;HSDPA&quot;</td></tr><tr><td>&quot;HSUPA&quot;</td></tr><tr><td>&quot;HSDPA&amp;HSUPA&quot;</td></tr><tr><td>&quot;LTE&quot;</td></tr><tr><td>&quot;UNKNOWN&quot;</td></tr><tr><td>URC的示例如下: +QIND:&quot;act&quot;,&quot;HSDPA&amp;HSUPA&quot;</td></tr><tr><td>+QIND:&quot;act&quot;,&quot;UNKNOWN&quot;</td></tr><tr><td>&quot;act&quot;的描述如下: 1. 若模块未注册网络，则&lt;actvalue&gt;为&quot;UNKNOWN&quot;。 2. 如果配置为打开，则将立即上报&quot;act&quot;的URC。仅当网络制式发生变化时，才会上报新的URC。</td></tr><tr><td>&quot;sqi&quot;</td><td>参考信号接收功率、参考接收质量和信号与干扰加噪声比变化指示（默认关闭）。若配置为打开，将上报URC: +QIND:&quot;SQI&quot;,&lt;RSRP&gt;,&lt;RSRQ&gt;,&lt;SINR&gt;</td></tr></table>

<table><tr><td></td><td>&lt;RSRP&gt;</td><td>整型。参考信号接收功率。单位: dBm。(参考 3GPP 36.214 第 5.1.1 章)</td></tr><tr><td></td><td>&lt;RSRQ&gt;</td><td>整型。参考接收质量。单位: dB。(参考 3GPP 36.214 第 5.1.3 章)</td></tr><tr><td></td><td>&lt;SINR&gt;</td><td>整型。信号与干扰加噪声比。范围: -20~30; 单位: dB。</td></tr><tr><td></td><td>&quot;phonebook&quot;</td><td>传入电话本指示(默认打开)。相关 URC 为: +QIND: PB DONE</td></tr><tr><td></td><td>&quot;ring&quot;</td><td>来电指示(默认打开)。相关 URC 为: RING</td></tr><tr><td></td><td>&quot;nocarrier&quot;</td><td>来电挂机指示(默认打开)。相关 URC 为: NO CARRIER</td></tr><tr><td>&lt;enable&gt;</td><td colspan="2">整型。打开或关闭指定 URC 的上报。</td></tr><tr><td></td><td colspan="2">0 关闭</td></tr><tr><td></td><td colspan="2">1 打开</td></tr><tr><td>&lt;savetonvram&gt;</td><td colspan="2">整型。是否将参数配置保存至 NVM。</td></tr><tr><td></td><td colspan="2">0 不保存</td></tr><tr><td></td><td colspan="2">1 保存</td></tr><tr><td>&lt;err&gt;</td><td colspan="2">错误码。参考第 12.5 章。</td></tr></table>

# 5 (U)SIM 卡相关命令

# 5.1. AT+CIMI 查询 IMSI

该命令用于查询(U)SIM卡的国际移动用户识别码（IMSI），IMSI允许TE识别MT中的(U)SIM卡或UICC（GSM 或者(U)SIM）中的活动应用程序。

<table><tr><td colspan="2">AT+CIMI 查询 IMSI</td></tr><tr><td>测试命令</td><td>响应</td></tr><tr><td>AT+CIMI=?</td><td>OK</td></tr><tr><td>执行命令</td><td>响应</td></tr><tr><td>AT+CIMI</td><td></td></tr><tr><td></td><td>OK</td></tr><tr><td></td><td>若错误与ME功能相关:</td></tr><tr><td></td><td>+CME ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>-</td></tr><tr><td>参考</td><td></td></tr><tr><td>3GPP TS 27.007</td><td></td></tr></table>

# 参数

<IMSI> 字符串类型。国际移动用户识别码（无双引号的字符串）。<err> 错误码。参考第12.5 章。

# 举例

AT+CIMI460023210226023 //查询 ME 中的(U)SIM 卡的 IMSI。OK

# 5.2. AT+CLCK 功能锁定

该命令用于锁定、解锁 MT 或者网络功能，以及查询锁定状态。当正在设置或查询网络功能时，可中止该命令。该命令一般需要用到密码。当查询网络服务状态（<mode>为 2）时，若所有<class>类型的服务状态未激活，则命令响应行应返回未激活的情况。PF、PN、PU、PP和PC 锁的默认密钥为"12341234"。

<table><tr><td colspan="2">AT+CLCK 功能锁定</td></tr><tr><td>测试命令
AT+CLCK=?</td><td>响应
+CLCK: (支持的&lt;fac&gt;列表)
OK</td></tr><tr><td>设置命令
AT+CLCK=&lt;fac&gt;,&lt;mode&gt;[,&lt;passwd&gt;[,&lt;class&gt;]]</td><td>响应
当&lt;mode&gt;不等于2且命令执行成功:
OK
当&lt;mode&gt;等于2且命令执行成功:
+CLCK: &lt;status&gt;[,&lt;class}]
[+CLCK: &lt;status&gt;[,&lt;class&gt;]
[...] OK
若错误与ME功能相关:
+CME ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>5秒</td></tr><tr><td>特性说明</td><td>-</td></tr><tr><td>参考
3GPP TS 27.007</td><td></td></tr></table>

# 参数

<table><tr><td>&lt;fac&gt;</td><td colspan="2">字符串类型。</td></tr><tr><td></td><td>"SC"</td><td>(U)SIM（锁定卡槽中当前所选的(U)SIM/UICC卡)。(U)SIM/UICC在MT开机且执行锁定命令时需要一个密码</td></tr><tr><td></td><td>"AO"</td><td>BAOC（禁止所有呼出，详情参考3GPP TS 22.088 clause 1)</td></tr><tr><td></td><td>"OI"</td><td>BOIC（禁止所有国际呼出，详情参考3GPP TS 22.088 clause 1)</td></tr><tr><td></td><td>"OX"</td><td>BOIC-exHC（禁止所有国际呼出，归属国除外，详情参考3GPP TS 22.088 clause 1)</td></tr><tr><td></td><td>"AI"</td><td>BAIC（禁止所有呼入，详情参考3GPP TS 22.088 clause 2)</td></tr><tr><td></td><td>"IR"</td><td>BIC-Roam（归属地以外漫游时，禁止所有呼入，详情参考3GPP TS 22.088 clause 2)</td></tr><tr><td></td><td>"AB"</td><td>禁止所有业务（详情参考3GPP TS 22.030），仅当&lt;mode&gt;=0时有效</td></tr><tr><td></td><td>"AG"</td><td>禁止呼出业务（详情参考3GPP TS 22.030），仅当&lt;mode&gt;=0时有效</td></tr><tr><td></td><td>"AC"</td><td>禁止呼入业务（详情参考3GPP TS 22.030），仅当&lt;mode&gt;=0时有效</td></tr><tr><td></td><td>"FD"</td><td>UICC（GSM或(U)SIM）固定拨号存储器功能中的(U)SIM卡或活动应用程序（若当前会话中PIN2未完成身份验证，则需在&lt;passwd&gt;中输入PIN2）</td></tr><tr><td></td><td>"PF"</td><td>将电话锁定到最先插入的(U)SIM/UICC卡（在本文档中也称为PH-FSIM）（当插入其他(U)SIM/UICC卡时，MT需要一个密码）</td></tr><tr><td></td><td>"PN"</td><td>网络个性化（详情参考3GPP TS 22.022）</td></tr><tr><td></td><td>"PU"</td><td>网络子集个性化（详情参考3GPP TS 22.022）</td></tr><tr><td></td><td>"PP"</td><td>服务供应商个性化（详情参考3GPP TS 22.022）</td></tr><tr><td></td><td>"PC"</td><td>企业个性化（详情参考3GPP TS 22.022）</td></tr><tr><td>&lt;mode&gt;</td><td colspan="2">整型。操作模式。</td></tr><tr><td></td><td>0</td><td>解锁</td></tr><tr><td></td><td>1</td><td>锁定</td></tr><tr><td></td><td>2</td><td>查询状态</td></tr><tr><td>&lt;passwd&gt;</td><td colspan="2">字符串类型。密码。</td></tr><tr><td>&lt;class&gt;</td><td colspan="2">整型。数据类别。</td></tr><tr><td></td><td>1</td><td>语音</td></tr><tr><td></td><td>2</td><td>数据</td></tr><tr><td></td><td>4</td><td>传真</td></tr><tr><td></td><td>7</td><td>短消息以外所有电话通讯</td></tr><tr><td></td><td>8</td><td>短消息</td></tr><tr><td></td><td>16</td><td>数据线路同步</td></tr><tr><td></td><td>32</td><td>数据线路异步</td></tr><tr><td>&lt;status&gt;</td><td colspan="2">整型。设备状态。</td></tr><tr><td></td><td>0</td><td>未锁定</td></tr><tr><td></td><td>1</td><td>已锁定</td></tr><tr><td>&lt;err&gt;</td><td colspan="2">错误码。参考第12.5章。</td></tr></table>

# 举例

<table><tr><td>AT+CLCK=&quot;SC&quot;,2</td><td>//查询(U)SIM卡状态。</td></tr><tr><td>+CLCK:0</td><td>//U)SIM卡未被锁定。</td></tr><tr><td>OK</td><td></td></tr><tr><td>AT+CLCK=&quot;SC&quot;,1,&quot;1234&quot;</td><td>//锁定U(SIM)卡，且密码为&quot;1234&quot;。</td></tr><tr><td>OK</td><td></td></tr><tr><td>AT+CLCK=&quot;SC&quot;,2</td><td>//查询(U)SIM卡状态。</td></tr><tr><td>+CLCK:1</td><td>//U)SIM卡被锁定。</td></tr><tr><td>OK</td><td></td></tr><tr><td>AT+CLCK=&quot;SC&quot;,0,&quot;1234&quot;</td><td>//解锁(U)SIM卡。</td></tr><tr><td>OK</td><td></td></tr></table>

# 5.3. AT+CPIN PIN 管理

该命令用于输入密码或查询模块在操作前是否需要输入密码，密码可为(U)SIM PIN、(U)SIM PUK、PH-SIM PIN 等。如果要输入两次 PIN，TA将自动重复输入 PIN。如果没有PIN 请求待处理，则不会采取任何措施，并且将返回+CME ERROR 给 TE。

如果 MT PIN 的类型为(U)SIM PUK 或(U)SIM PUK2，则需要输入第二个参数<new_pin>，用于替换(U)SIM 中的旧 PIN 码。

<table><tr><td colspan="2">AT+CPIN PIN管理</td></tr><tr><td>测试命令</td><td>响应</td></tr><tr><td>AT+CPIN=?</td><td>OK</td></tr><tr><td>查询命令</td><td>响应</td></tr><tr><td>AT+CPIN?</td><td>TA返回字母数字格式，指示是否需要密码。+CPIN: &lt;code&gt;OK</td></tr><tr><td>设置命令</td><td>响应</td></tr><tr><td>AT+CPIN=&lt;pin&gt;[,&lt;newpin&gt;]</td><td>OK</td></tr><tr><td></td><td>若错误与ME功能相关: +CME ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>5 s</td></tr><tr><td>特性说明</td><td>-</td></tr><tr><td>参考3GPP TS 27.007</td><td></td></tr></table>

# 参数

<table><tr><td>&lt;code&gt;</td><td>字符串类型。</td><td></td></tr><tr><td></td><td>READY</td><td>无密码等待输入 MT</td></tr><tr><td></td><td>SIM PIN</td><td>MT 正在等待输入(U)SIM PIN</td></tr><tr><td></td><td>SIM PUK</td><td>MT 正在等待输入(U)SIM PUK</td></tr><tr><td></td><td>SIM PIN2</td><td>MT 正在等待输入(U)SIM PIN2</td></tr><tr><td></td><td>SIM PUK2</td><td>MT 正在等待输入(U)SIM PUK2</td></tr><tr><td></td><td>PH-NET PIN</td><td>MT 正在等待输入网络个性化密码</td></tr><tr><td></td><td>PH-NET PUK</td><td>MT 正在等待输入网络个性化解锁密码</td></tr><tr><td></td><td>PH-NETSUB PIN</td><td>MT 正在等待输入网络子集个性化密码</td></tr><tr><td></td><td>PH-NETSUB PUK</td><td>MT 正在等待输入网络子集个性化解锁密码</td></tr><tr><td></td><td>PH-SP PIN</td><td>MT 正在等待输入服务提供商的个性化密码</td></tr><tr><td></td><td>PH-SP PUK</td><td>MT 正在等待输入服务提供商的个性化解锁密码</td></tr><tr><td></td><td>PH-CORP PIN</td><td>MT 正在等待输入企业个性化密码</td></tr><tr><td></td><td>PH-CORP PUK</td><td>MT 正在等待输入企业个性化解锁密码</td></tr><tr><td>&lt;pin&gt;</td><td colspan="2">字符串类型。密码。请求的密码类型为 PUK,例如(U)SIM PUK1、PH-FSIM PUK 或者其他密码,则必须输入&lt;newpin&gt;。</td></tr><tr><td>&lt;newpin&gt;</td><td colspan="2">字符串类型。新密码。若请求的密码类型为 PUK,则需要重新输入新密码。</td></tr><tr><td>&lt;err&gt;</td><td colspan="2">错误码。参考第12.5章。</td></tr></table>

# 举例

```txt
//输入PIN  
AT+CPIN?  
+CPIN: SIM PIN //正在等待输入(U)SIM PIN码。  
OK  
AT+CPIN=1234 //输入PIN码。  
OK  
+CPIN: READY  
AT+CPIN? //已输入PIN码。  
+CPIN: READY  
OK  
//输入PUK和PIN  
AT+CPIN?  
+CPIN: SIM PUK //正在等待输入(U)SIM PUK码。  
OK  
AT+CPIN="26601934","1234" //输入PUK码和新密码。  
OK  
+CPIN: READY  
AT+CPIN?  
+CPIN: READY //已输入PUK码。  
OK
```

# 5.4. AT+CPWD 修改密码

该命令用于修改 AT+CLCK 定义的功能锁定密码。测试命令返回两个参数，分别列出可用的功能及其密码的最大长度。

<table><tr><td colspan="2">AT+CPWD 修改密码</td></tr><tr><td>测试命令
AT+CPWD=?</td><td>响应
+CPWD: (支持的&lt;face&gt;列表),&lt;pwdlength&gt;OK</td></tr><tr><td>设置命令
AT+CPWD=&lt;fac&gt;,&lt;oldpwd&gt;,&lt;newpwd&gt;</td><td>响应
OK
若错误与ME功能相关:
+CME ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>5秒</td></tr><tr><td>特性说明</td><td>-</td></tr><tr><td>参考
3GPP TS 27.007</td><td></td></tr></table>

# 参数

<table><tr><td>&lt;fac&gt;</td><td>字符串类型。</td></tr><tr><td></td><td>&quot;SC&quot; (U)SIM(锁定卡槽中当前所选的(U)SIM/UICC卡)。(U)SIM/UICC在MT开机且执行锁定命令时需要一个密码</td></tr><tr><td></td><td>&quot;AO&quot; BAOC(禁止所有呼出,详情参考3GPP TS 22.088 clause 1)</td></tr><tr><td></td><td>&quot;OI&quot; BOIC(禁止所有国际呼出,详情参考3GPP TS 22.088 clause 1)</td></tr><tr><td></td><td>&quot;OX&quot; BOIC-exHC(禁止所有国际呼出,归属国除外,详情参考3GPP TS 22.088 clause 1)</td></tr><tr><td></td><td>&quot;AI&quot; BAIC(禁止所有呼入,详情参考3GPP TS 22.088 clause 2)</td></tr><tr><td></td><td>&quot;IR&quot; BIC-Roam(归属地以外漫游时,禁止所有呼入,详情参考3GPP TS 22.088 clause 2)</td></tr><tr><td></td><td>&quot;AB&quot; 禁止所有业务(详情参考3GPP TS 22.030),仅当&lt;mode&gt;=0时有效</td></tr><tr><td></td><td>&quot;AG&quot; 禁止呼出业务(详情参考3GPP TS 22.030),仅当&lt;mode&gt;=0时有效</td></tr><tr><td></td><td>&quot;AC&quot; 禁止呼入业务(详情参考3GPP TS 22.030),仅当&lt;mode&gt;=0时有效</td></tr><tr><td></td><td>&quot;P2&quot; (U)SIM PIN2</td></tr><tr><td>&lt;pwdlength&gt;</td><td>整型。密码最大长度。</td></tr><tr><td>&lt;oldpwd&gt;</td><td>字符串类型。从用户界面或使用该命令指定的密码。</td></tr><tr><td>&lt;newpwd&gt;</td><td>字符串类型。新密码。</td></tr><tr><td>&lt;err&gt;</td><td>错误码。参考第12.5章。</td></tr></table>

# 举例

```txt
AT+CPIN? +CPIN: READY 
```

```txt
OK  
AT+CPWD="SC","1234","4321" //修改(U)SIM卡密码为"4321"。  
OK  
//重启模块或重新激活(U)SIM卡  
AT+CPIN? //查询PIN码被锁定  
+CPIN: SIM PIN  
OK  
AT+CPIN="4321" //必须输入PIN码以定义新密码"4321"。  
OK  
+CPIN: READY
```

# 5.5. AT+CSIM 通用(U)SIM 卡访问

该命令允许通过 TE 上的远程应用直接控制安装在当前所选卡槽中的(U)SIM 卡。而且 TE 应在GSM/UMTS 指定的帧内处理(U)SIM 卡信息。

<table><tr><td colspan="2">AT+CSIM 通用(U)SIM 卡访问</td></tr><tr><td>测试命令</td><td>响应</td></tr><tr><td>AT+CSIM=?</td><td>OK</td></tr><tr><td>设置命令</td><td>响应</td></tr><tr><td>AT+CSIM=&lt;length&gt;,&lt;command&gt;</td><td>+CSIM:&lt;length&gt;,&lt;response&gt;</td></tr><tr><td></td><td>OK</td></tr><tr><td></td><td>若错误与ME功能相关:</td></tr><tr><td></td><td>+CME ERROR:&lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>-</td></tr><tr><td>参考</td><td></td></tr><tr><td>3GPP TS 27.007</td><td></td></tr></table>

# 参数

```txt
<length> 整型。<command>或<response>字符串的长度。  
<command> MT发送至(U)SIM卡的命令，格式参考3GPPTS51.011。  
<response> (U)SIM卡向MT发送的响应，格式参考3GPPTS51.011。  
<err> 错误码。参考第12.5章。
```

# 5.6. AT+CRSM (U)SIM 卡受限访问

该命令可以对(U)SIM 数据库的进行简单而有限的访问，用于向 MT 传输(U)SIM 命令编号（<command>）及其所需的参数。

<table><tr><td colspan="2">AT+CRSM (U)SIM 卡受限访问</td></tr><tr><td>测试命令</td><td>响应</td></tr><tr><td>AT+CRSM=?</td><td>OK</td></tr><tr><td>设置命令</td><td>响应</td></tr><tr><td>AT+CRSM=&lt;command&gt;[,&lt;fileld&gt;[,&lt;P1&gt;,&lt;P2&gt;,&lt;P3&gt;[,&lt;data&gt;]][,&lt;pathld&gt;]]</td><td>+CRSM: &lt;sw1&gt;,&lt;sw2&gt;[,&lt;response&gt;]OK若错误与ME功能相关: +CME ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>-</td></tr><tr><td>参考</td><td></td></tr><tr><td>3GPP TS 27.007</td><td></td></tr></table>

# 参数

<table><tr><td>&lt;command&gt;</td><td>整型。(U)SIM命令编号。</td></tr><tr><td></td><td>176 READ BINARY(读取二进制文件)</td></tr><tr><td></td><td>178 READ RECORD(读取记录内容)</td></tr><tr><td></td><td>192 GET RESPONSE(获取响应)</td></tr><tr><td></td><td>214 UPDATE BINARY(更新二进制文件)</td></tr><tr><td></td><td>220 UPDATE RECORD(更新记录内容)</td></tr><tr><td></td><td>242 STATUS(状态查询)</td></tr><tr><td>&lt;fileld&gt;</td><td>整型。对于&lt;command&gt;来说,它是(U)SIM上基本数据文件的标识符。</td></tr><tr><td>&lt;P1&gt;, &lt;P2&gt;, &lt;P3&gt;</td><td>整型。MT传送到(U)SIM卡的参数。除GET RESPONSE和STATUS外,其他命令均需包含此参数。参数值参考3GPP TS 51.011。</td></tr><tr><td>&lt;data&gt;</td><td>十六进制字符格式。待写入到(U)SIM卡上的信息。详情参考AT+CSCS。</td></tr><tr><td>&lt;pathld&gt;</td><td>十六进制字符格式。UICC中基本文件路径。</td></tr><tr><td>&lt;sw1&gt;, &lt;sw2&gt;</td><td>整型。(U)SIM关于实际命令执行的信息。在命令执行成功或失败时,这些参数都会传递给TE。</td></tr><tr><td>&lt;response&gt;</td><td>十六进制字符串格式。命令发送成功后的响应。详情参考AT+CSCS。STATUS和GET RESPONSE返回有关当前基本数据字段信息,该信息包括文件类型及其大小,参考3GPP TS 51.011。在READ BINARY、READ RECORD或RETRIEVE 0DATA命令之后,将返回所请求的数据。成功执行UPDATE BINARY、UPDATE RECORD或SET DATA命令后,不会返回&lt;response&gt;。</td></tr></table>

<err> 

错误码。参考第12.5 章。

# 5.7. AT+QCCID 查询 ICCID

该命令用于查询(U)SIM卡的集成电路卡识别码（ICCID）。


AT+QCCID 查询 ICCID


<table><tr><td>测试命令
AT+QCCID=?</td><td>响应
OK</td></tr><tr><td>执行命令
AT+QCCID</td><td>响应
+QCCID: &lt;ICCID&gt;</td></tr><tr><td></td><td>OK
或者
ERROR</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>-</td></tr></table>

# 参数

<ICCID> 整型。(U)SIM 卡的集成电路卡识别码。

# 举例

```txt
AT+QCCID //查询(U)SIM卡的ICCID。  
+QCCID:89860025128306012474  
OK
```

# 5.8. AT+QPINC 获取 PIN 剩余重试次数

该命令用于查询剩余输入(U)SIM PIN/PUK 密码的次数。


AT+QPINC 获取 PIN 剩余重试次数


<table><tr><td>测试命令
AT+QPINC=?</td><td>响应
+QPINC: (支持的&lt;facility&gt;列表)</td></tr></table>

<table><tr><td></td><td>OK</td></tr><tr><td>查询命令AT+QPINC?</td><td>响应+QPINC: &quot;SC&quot;,&lt;PIN counter&gt;,&lt;PUK counter&gt;+QPINC: &quot;P2&quot;,&lt;PIN counter&gt;,&lt;PUK counter&gt;OK</td></tr><tr><td>设置命令AT+QPINC=&lt;facility&gt;</td><td>响应+QPINC: &lt;facility&gt;,&lt;PIN counter&gt;,&lt;PUK counter&gt;OK或者ERROR若错误与ME功能相关:+CME ERROR:&lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>-</td></tr></table>

# 参数

```txt
<facility> 字符串类型。"SC"(U)SIM PIN"P2"(U)SIM PIN2  
<PIN counter> 整型。剩余输入PIN密码的次数。范围：0~3。  
<PUK counter> 整型。剩余输入PUK密码的次数。范围：0~10。  
<err> 错误码。参考第12.5章。
```

# 5.9. AT+QINISTAT 查询(U)SIM 卡初始化状态

该命令用于查询(U)SIM卡初始化状态。

<table><tr><td colspan="2">AT+QINISTAT 查询(U)SIM 卡初始化状态</td></tr><tr><td>测试命令
AT+QINISTAT=?</td><td>响应
+QINISTAT: (支持的 status&gt;列表)
OK</td></tr><tr><td>执行命令
AT+QINISTAT</td><td>响应
+QINISTAT: &lt;status&gt;
OK</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>-</td></tr></table>

# 参数

<table><tr><td>&lt;status&gt;</td><td>整型。(U)SIM卡初始化状态。实际值是以下四个数字中任意几个数字之和（例如：7=1+2 +4表示CPIN READY+SMS DONE+PB DONE，即CPIN已就绪，SMS初始化完成且电 话簿初始化完成）。</td></tr><tr><td></td><td>0 初始化状态</td></tr><tr><td></td><td>1 CPIN已就绪，可执行锁定/解锁PIN操作</td></tr><tr><td></td><td>2 SMS初始化完成</td></tr><tr><td></td><td>4 电话簿初始化完成</td></tr></table>

# 5.10. AT+QSIMDET (U)SIM 卡检测

该命令用于启用(U)SIM 卡的热插拔功能。GPIO 中断用于检测(U)SIM 卡，插入(U)SIM 卡时需设置(U)SIM卡检测引脚的电平。

<table><tr><td colspan="2">AT+QSIMDET (U)SIM 卡检测</td></tr><tr><td>测试命令
AT+QSIMDET=?</td><td>响应
+QSIMDET: (支持的&lt;enable&gt;列表), (支持的&lt;insert_level&gt;列表)
OK</td></tr><tr><td>查询命令
AT+QSIMDET?</td><td>响应
+QSIMDET: &lt;enable&gt;, &lt;insert_level&gt;OK</td></tr><tr><td>设置命令
AT+QSIMDET=&lt;enable&gt;,&lt;insertlevel&gt;</td><td>响应
OK
或者
ERROR</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>该命令重启后生效;
参数配置自动保存。</td></tr></table>

# 参数

<table><tr><td>&lt;enable&gt;</td><td>整型。启用/禁用(U)SIM卡检测功能。</td></tr><tr><td></td><td>0 禁用</td></tr><tr><td></td><td>1 启用</td></tr><tr><td>&lt;insert_level&gt;</td><td>整型。插入(U)SIM卡时，引脚检测的电平。</td></tr><tr><td></td><td>0 低电平</td></tr><tr><td></td><td>1 高电平</td></tr></table>

# 备注

若配置的<insert_level>值与硬件设计不一致，则热插拔功能将无效。

# 举例

```txt
AT+QSIMDET=1,0 //(U)SIM卡插入时，(U)SIM检测引脚电平设为低电平 OK <Remove(U)SIM card> +CPIN:NOT READY <Insert(U)SIM card> +CPIN:READY //CPIN已就绪
```

# 5.11. AT+QSIMSTAT (U)SIM 卡插拔状态上报

该命令用于查询/启用/禁用(U)SIM卡的插拔状态上报功能。

<table><tr><td colspan="2">AT+QSIMSTAT (U)SIM 卡插拔状态上报</td></tr><tr><td>测试命令
AT+QSIMSTAT=?</td><td>响应
+QSIMSTAT: (支持的&lt;enable&gt;列表)
OK</td></tr><tr><td>查询命令
AT+QSIMSTAT?</td><td>响应
+QSIMSTAT: &lt;enable&gt;,&lt;inserted.status&gt;OK</td></tr><tr><td>设置命令
AT+QSIMSTAT=&lt;enable&gt;</td><td>响应
OK
或者
ERROR</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr></table>

特性说明

该命令重启后生效；

参数配置自动保存。

# 参数

<enable> 

整型。启用/禁用(U)SIM卡插拔状态上报功能。当开启时，将上报URC +QSIMSTAT:

<enable>,<inserted_status>指示(U)SIM 卡的插拔状态。

0 禁用

1 启用

<inserted_status> 

整型。(U)SIM 卡的插拔状态。该参数不允许配置。

0 拔出

1 插入

2 未知状态。该状态出现在(U)SIM卡初始化之前

# 举例

AT+QSIMSTAT? 

//查询(U)SIM卡的插拔状态。

+QSIMSTAT: 0,1 

OK 

AT+QSIMDET=1,0 

OK 

AT+QSIMSTAT=1 //使能(U)SIM卡的插拔状态上报功能。

OK 

AT+QSIMSTAT? 

+QSIMSTAT: 1,1 

OK 

<Remove (U)SIM card> 

+QSIMSTAT : 1,0 //上报(U)SIM 卡的插拔状态：拔出。

+CPIN: NOT READY 

AT+QSIMSTAT? 

+QSIMSTAT: 1,0 

OK 

<Insert (U)SIM card> 

+QSIMSTAT: 1,1 //上报(U)SIM 卡的插拔状态：插入。

+CPIN: READY 

# 5.12. AT+QDSIM 选择(U)SIM 卡

该命令用于选择当前场景所使用的(U)SIM 卡。


AT+QDSIM 选择(U)SIM 卡


<table><tr><td>测试命令
AT+QDSIM=?</td><td>响应
+QDSIM: (支持的&lt;simld&gt;列表)
OK</td></tr><tr><td>查询命令
AT+QDSIM?</td><td>响应
+QDSIM: &lt;simld&gt;
OK</td></tr><tr><td>设置命令
AT+QDSIM=&lt;simld&gt;</td><td>响应
OK
或者
ERROR
若错误与ME功能相关:
+CME ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>50秒</td></tr><tr><td>特性说明</td><td>该命令立即生效;
参数配置自动保存。</td></tr></table>

# 参数

<simID> 整型。(U)SIM 卡 ID。

0 SIM1 

1 SIM2 

<err> 错误码。请参考第12.5 章。

# 举例

AT+QDSIM=0 //选择 SIM1

OK 

AT+QDSIM? //查询当前使用的(U)SIM 卡

+QDSIM: 0 

OK 

# 备注

1. 执行 AT+QDSIM 切换卡后，若切换后的(U)SIM 卡槽未插卡或(U)SIM 卡无法识别，则切卡失败并报错。

2. 用户设备开机时，若系统检测当前卡槽无卡或(U)SIM 卡无法识别，则自动切换至另一张卡（另一张卡需存在且已初始化成功）。

3. 可根据 AT+QDSIM?返回结果确认切换(U)SIM 卡是否成功。

4. 该命令采用同步方式实现，在执行该命令后、返回响应前，该通道会被阻塞，无法在该通道执行其他 AT 命令。

5. 部分模块型号不支持该命令，详情请咨询移远通信技术支持。

# 6 网络服务命令

# 6.1. AT+COPS 选择运营商

该命令用于查询当前运营商及其状态，并允许设置自动或手动网络选择。

测试命令返回五个参数，分别代表网络中出现的运营商。若有任意参数不可用，则对应取值为空字段。返回运营商列表显示顺序为：归属地网络、(U)SIM卡推荐网络和其他网络。

查询命令返回当前找网模式和当前所选运营商。如果未选择任何运营商，则不会返回<format>、<oper>和<AcT>。

设置命令用于强制选择并注册 GSM/UMTS/LTE 网络运营商，即使所选的网络运营商不可用，也不可选择其他任何运营商（<mode> $^ { - 4 }$ 除外）。所选运营商名称的格式也应适用于查询命令AT+COPS?。

<table><tr><td colspan="2">AT+COPS 选择运营商</td></tr><tr><td>测试命令
AT+COPS=?</td><td>响应
+COPS: [支持的运营商列表(&lt;stat&gt;,长字符&lt;oper&gt;,短字符&lt;oper&gt;,数字&lt;oper&gt;[,&lt;AcT&gt;])][,(支持的&lt;mode&gt;列表),(支持的&lt;format&gt;列表)]</td></tr><tr><td></td><td>OK</td></tr><tr><td></td><td>若错误与ME功能相关:
+CME ERROR: &lt;err&gt;</td></tr><tr><td>查询命令
AT+COPS?</td><td>响应
+COPS: [/,&lt;format&gt;[,&lt;oper&gt;[,&lt;AcT]]</td></tr><tr><td></td><td>OK</td></tr><tr><td></td><td>若错误与ME功能相关:
+CME ERROR: &lt;err&gt;</td></tr><tr><td>设置命令
AT+COPS=&lt;mode&gt;[,&lt;format&gt;[,&lt;oper&gt;[,&lt;AcT]]]</td><td>响应
OK</td></tr><tr><td></td><td>若错误与ME功能相关:</td></tr><tr><td></td><td>+CME ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>300秒，取决于网络状态</td></tr><tr><td>特性说明</td><td>-</td></tr><tr><td>参考
3GPP TS 27.007</td><td></td></tr></table>

# 参数

<table><tr><td>&lt;stat&gt;</td><td>整型。运营商状态。</td></tr><tr><td></td><td>0 未知</td></tr><tr><td></td><td>1 可用运营商</td></tr><tr><td></td><td>2 当前选择的运营商</td></tr><tr><td></td><td>3 禁止选择的运营商</td></tr><tr><td>&lt;oper&gt;</td><td>字符串类型。运营商。&lt;format&gt;表示该字符串采用的格式。</td></tr><tr><td>&lt;mode&gt;</td><td>整型。网络选择模式。</td></tr><tr><td></td><td>0 自动搜网，省略&lt;oper&gt;</td></tr><tr><td></td><td>1 手动搜网，&lt;oper&gt;不可省略且&lt;AcT&gt;可选</td></tr><tr><td></td><td>2 手动注销网络</td></tr><tr><td></td><td>3 仅设置&lt;format&gt;(用于查询命令AT+COPS?)；不进行注册或注销（省略&lt;oper&gt;和&lt;AcT&gt;）；该取值不适用于查询命令的返回结果</td></tr><tr><td></td><td>4 手动和自动搜网的组合模式，&lt;oper&gt;字段不可省略。如果手动选择失败，将进入自动选择模式（&lt;mode&gt;=0）</td></tr><tr><td>&lt;format&gt;</td><td>整型。&lt;oper&gt;的格式。</td></tr><tr><td></td><td>0 长字符串格式，最多16个字符</td></tr><tr><td></td><td>1 短字符串格式</td></tr><tr><td></td><td>2 数字格式，GSM位置区域识别号码</td></tr><tr><td>&lt;AcT&gt;</td><td>整型。网络制式。取值3、4、5和6仅适用于当MS处于数据服务状态时查询命令的返回结果，且不可用于设置命令。</td></tr><tr><td></td><td>0 GSM</td></tr><tr><td></td><td>2 UTRAN</td></tr><tr><td></td><td>3 GSM W/EGPRS</td></tr><tr><td></td><td>4 UTRAN W/HSDPA</td></tr><tr><td></td><td>5 UTRAN W/HSUPA</td></tr><tr><td></td><td>6 UTRAN W/HSDPA and HSUPA</td></tr><tr><td></td><td>7 E-UTRAN</td></tr><tr><td></td><td>8 UTRAN HSPA+</td></tr><tr><td>&lt;err&gt;</td><td>错误码。参考第12.5章。</td></tr></table>

# 举例

<table><tr><td>AT+COPS=?</td><td>//列举当前所有的网络运营商</td></tr><tr><td colspan="2">+COPS: (1, &quot;CHN-UNICOM&quot;, &quot;UNICOM&quot;, &quot;46001&quot;, 2), (1, &quot;CHN-UNICOM&quot;, &quot;UNICOM&quot;, &quot;46001&quot;, 0), (2, &quot;CHN-UNICOM&quot;, &quot;UNICOM&quot;, &quot;46001&quot;, 7), (1, &quot;CHN-CT&quot;, &quot;CT&quot;, &quot;46011&quot;, 7), (3, &quot;CHINA MOBILE&quot;, &quot;CMCC&quot;, &quot;46</td></tr></table>

```txt
000",0),,(0,1,2,3,4),(0,1,2)  
OK  
AT+COPS? //查询当前选择的网络运营商  
+COPS: 0,0,"CHN-UNICOM",7  
OK
```

# 6.2. AT+CREG CS 域网络注册状态

查询命令返回CS域网络注册状态和结果码显示状态。<stat>表示ME的网络注册状态。仅当ME注册到网络和 $< n > = 2$ 时，才会返回位置信息<lac>和<ci>。

设置命令设置是否上报URC并在<n>=1且ME网络注册状态发生变化时，控制是否显示URC +CREG:<stat>。

<table><tr><td colspan="2">AT+CREG CS域网络注册状态</td></tr><tr><td rowspan="2">测试命令
AT+CREG=?</td><td>响应
+CREG: (支持的&lt;n&gt;列表)</td></tr><tr><td>OK</td></tr><tr><td rowspan="3">查询命令
AT+CREG?</td><td>响应
+CREG: &lt;n&gt;,&lt;stat&gt;[,&lt;lac&gt;,&lt;ci&gt;[,&lt;AcT&gt;]]</td></tr><tr><td>OK</td></tr><tr><td>若错误与ME功能相关:
+CME ERROR: &lt;err&gt;</td></tr><tr><td>设置命令
AT+CREG[=&lt;n&gt;]</td><td>响应
OK</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>该命令立即生效;
需执行AT&amp;W保存参数配置</td></tr><tr><td>参考
3GPP TS 27.007</td><td></td></tr></table>

# 参数

```txt
整型。是否启用网络注册相关 URC。0 禁用网络注册 URC
```

1 启用网络注册URC+CREG: <stat>2 启用带有位置信息的网络注册URC:+CREG: $\left[\right],\left[\right]$ <stat> 整型。注册状态。0 未注册；ME当前未搜索要注册的运营商1 已注册，归属地网络2 未注册，ME正在搜索要注册的运营商3 注册被拒绝4 未知状态5 已注册，漫游网络<lac> 字符串类型。位置区编号。2个字节（十六进制格式）。<ci> 字符串类型。小区ID。16位（GSM）或28位（UMTS/LTE）（十六进制格式）。<AcT> 整型。网络制式。0 GSM2 UTRAN3 GSMW/EGPRS4 UTRAN W/HSDPA5 UTRAN W/HSUPA6 UTRAN W/HSDPA and HSUPA7 E-UTRAN8 UTRAN HSPA+<err> 错误码。参考第12.5章。

# 举例

```txt
AT+CREG=1  
OK  
+CREG: 1 //URC上报ME已经注册到归属地网络。  
AT+CREG=2 //启用带有位置信息的网络注册URC。  
OK  
+CREG: 1,"D509","80D413D",7 //URC上报带小区ID和位置区号的运营商。
```

# 6.3. AT+CSQ 查询信号强度

该命令用于查询当前服务小区接收信号强度<rssi>和信道误码率<ber>。

测试命令返回TA 支持的值。

执行命令获取 ME 返回的接收信号强度指示<rssi>和信道误码率<ber>。

<table><tr><td colspan="2">AT+CSQ 查询信号强度</td></tr><tr><td rowspan="2">测试命令
AT+CSQ=?</td><td>响应
+CSQ: (支持的&lt;rssi&gt;列表), (支持的&lt;ber&gt;列表)</td></tr><tr><td>OK</td></tr><tr><td rowspan="3">执行命令
AT+CSQ</td><td>响应
+CSQ: &lt;rssi&gt;,&lt;ber&gt;</td></tr><tr><td>OK</td></tr><tr><td>若错误与ME功能相关:
+CME ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>-</td></tr><tr><td>参考
3GPP TS 27.007</td><td></td></tr></table>

# 参数

<table><tr><td colspan="2">整型。接收信号强度指示。</td></tr><tr><td>0</td><td>小于等于-113 dBm</td></tr><tr><td>1</td><td>-111 dBm</td></tr><tr><td>2~30</td><td>-109 ~ -53 dBm</td></tr><tr><td>31</td><td>大于等于-51 dBm</td></tr><tr><td>99</td><td>未知或不可测</td></tr><tr><td>100</td><td>小于等于-116 dBm</td></tr><tr><td>101</td><td>-115 dBm</td></tr><tr><td>102~190</td><td>-114 ~ -26 dBm</td></tr><tr><td>191</td><td>大于等于-25 dBm</td></tr><tr><td>199</td><td>未知或不可测</td></tr><tr><td>100~199</td><td>扩展用于 TD-SCDMA 指示接收信号码功率（RSCP）</td></tr><tr><td colspan="2">整型。信道误码率。百分比格式。</td></tr><tr><td>0~7</td><td>3GPP TS 45.008 第 8.2.4 章表格中的 RxQual 值。</td></tr><tr><td>99</td><td>未知或不可测</td></tr><tr><td colspan="2">错误码。参考第 12.5 章。</td></tr></table>

# 举例

```txt
AT+CSQ=? +CSQ: (0-31,99), (0-7,99) 
```

OK 

AT+CSQ 

+CSQ: 28,99 

//查询当前接收信号强度为 28，误码率未知或不可测。

OK 

# 备注

执行网络相关命令（如 AT+CCWA 和 $A T + C C F C$ ）后，建议等待 3 秒再执行 $_ { A T + C S Q }$ 以确保之前执行的命令所需的网络访问已经完成。

# 6.4. AT+CPOL 配置首选运营商列表

该命令用于配置或者查询首选运营商列表。

<table><tr><td colspan="2">AT+CPOL 配置首选运营商列表</td></tr><tr><td>测试命令
AT+CPOL=?</td><td>响应
+CPOL: (支持的,index&gt;列表), (支持的.format&gt;列表)
OK</td></tr><tr><td>查询命令
AT+CPOL?</td><td>响应
查询首选运营商的列表:
+CPOL: &lt;index&gt;,&lt;format&gt;,&lt;oper&gt;[,&lt;GSM&gt;,&lt;GSM_compart&gt;,&lt;UTRAN&gt;,&lt;E-UTRAN&gt;,&lt;NG-RAN&gt;,&lt;RESERVE}]
[+CPOL: &lt;index&gt;,&lt;format&gt;,&lt;oper&gt;[,&lt;GSM&gt;,&lt;GSM_compart&gt;,&lt;UTRAN&gt;,&lt;E-UTRAN&gt;,&lt;NG-RAN&gt;,&lt;RESERVE]]] [...]
OK</td></tr><tr><td>设置命令
AT+CPOL=&lt;index&gt;[,&lt;format&gt;[,&lt;oper&gt;[&lt;GSM&gt;,&lt;GSM_compart&gt;,&lt;UTRAN&gt;],&lt;E-UTRAN&gt;]]</td><td>响应
配置首选运营商列表:
OK
或者
ERROR
若指定(index&gt;但省略&lt;oper&gt;，后面的参数都将被省略。</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>-</td></tr><tr><td>参考
3GPP TS 27.007</td><td></td></tr></table>

# 参数

<table><tr><td>&lt;index&gt;</td><td>整型。(U)SIM卡PLMN的顺序。</td></tr><tr><td>&lt;format&gt;</td><td>整型。&lt;oper&gt;的显示格式。</td></tr><tr><td></td><td>0 长字符串格式</td></tr><tr><td></td><td>1 短字符串格式</td></tr><tr><td></td><td>2 数字格式</td></tr><tr><td>&lt;oper&gt;</td><td>字符串类型。&lt;format&gt;表示该参数格式采用字符串格式还是数字格式（参考AT+COPS）。</td></tr><tr><td>&lt;GSM&gt;</td><td>整型。是否选择GSM网络制式。</td></tr><tr><td></td><td>0 未选</td></tr><tr><td></td><td>1 选定</td></tr><tr><td>&lt;GSM_compact&gt;</td><td>整型。是否选择GSM compact网络制式。</td></tr><tr><td></td><td>0 未选</td></tr><tr><td></td><td>1 选定</td></tr><tr><td>&lt;UTRAN&gt;</td><td>整型。是否选择UTRAN网络制式。</td></tr><tr><td></td><td>0 未选</td></tr><tr><td></td><td>1 选定</td></tr><tr><td>&lt;E-UTRAN&gt;</td><td>整型。是否选择E-UTRAN网络制式。</td></tr><tr><td></td><td>0 未选</td></tr><tr><td></td><td>1 选定</td></tr><tr><td>&lt;NG-RAN&gt;</td><td>整型。是否选择NG-RAN网络制式（暂不支持）。</td></tr><tr><td></td><td>0 未选</td></tr><tr><td></td><td>1 选定</td></tr><tr><td>&lt;RESERVE&gt;</td><td>整型，是否选择保留。</td></tr><tr><td></td><td>0 未选</td></tr><tr><td></td><td>1 选定</td></tr></table>

# 备注

网络制式选择参数<GSM>、<GSM_compact>、<UTRAN>和<E-UTRAN>对于具有网络制式的 PLMN选择器的(U)SIM卡或UICC 卡来说是必须的。

# 6.5. AT+COPN 查询运营商名称列表

该命令用于从ME查询运营商名称列表，命令返回ME 存储器中字符串格式（<alphan>）和数字格式（<numericn>）的运营商名称。

<table><tr><td colspan="2">AT+COPN 查询运营商名称列表</td></tr><tr><td>测试命令</td><td>响应</td></tr><tr><td>AT+COPN=?</td><td>OK</td></tr><tr><td>执行命令
AT+COPN</td><td>响应
+COPN: &lt;numeric1&gt;,&lt;alpha1&gt;[+COPN: &lt;numeric2&gt;,&lt;alpha2&gt;[...]]</td></tr><tr><td></td><td>OK</td></tr><tr><td></td><td>若错误与ME功能相关:
+CME ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>取决于运营商个数</td></tr><tr><td>特性说明</td><td>-</td></tr><tr><td>参考
3GPP TS 27.007</td><td></td></tr></table>

# 参数

```txt
<numeric> 字符串类型。数字格式的运营商名称（详情参考AT+COPS）。  
<alphan> 字符串类型。字符串格式的运营商名称（详情参考AT+COPS）。  
<err> 错误码。参考第12.5章。
```

# 备注

部分软件版本不支持该命令，详情请咨询移远通信技术支持。

# 6.6. AT+CTZU 自动更新时区

该命令用于启用或者禁用通过NITZ 自动更新时区功能。

<table><tr><td colspan="2">AT+CTZU 自动更新时区</td></tr><tr><td>测试命令
AT+CTZU=?</td><td>响应
+CTZU: (支持的&lt;onoff&gt;列表)</td></tr><tr><td></td><td>OK</td></tr><tr><td>查询命令
AT+CTZU?</td><td>响应
+CTZU: &lt;onoff&gt;</td></tr><tr><td></td><td>OK</td></tr><tr><td>设置命令
AT+CTZU=&lt;onoff&gt;</td><td>响应
OK</td></tr><tr><td></td><td>或者
ERROR</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>该命令重启后生效；
参数配置自动保存。</td></tr><tr><td>参考
3GPP TS 27.007</td><td></td></tr></table>

# 参数

<onoff> 

整型。自动更新时区模式。

0 禁用通过NITZ 自动更新时区

1 启用通过 NITZ 自动更新时区并更新 GMT 时间至 URC

3 启用通过 NITZ 自动更新时区并更新本地时间至 RTC

# 举例

```txt
AT+CTZU? +CTZU: 1   
OK   
AT+CTZU=? +CTZU: (0,1,3)   
OK   
AT+CTZU=0 OK   
AT+CTZU? +CTZU: 0   
OK 
```

# 6.7. AT+CTZR 上报时区变化

该命令用于启用或禁用时区变化事件的上报。若启用上报，则时区变化时 MT 会返回 URC +CTZV:<tz>或者+CTZE: <tz>,<dst>,<time>。

AT+CTZR 上报时区变化

测试命令

响应

AT+CTZR=? 

+CTZR: (支持的<reporting>列表)

<table><tr><td></td><td>OK</td></tr><tr><td>查询命令AT+CTZR?</td><td>响应+CTZR: OK</td></tr><tr><td>设置命令AT+CTZR=&lt;reporting&gt;</td><td>响应OK或者ERROR若错误与ME功能相关:CME ERROR:</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>该命令重启后生效;参数配置自动保存。</td></tr><tr><td>参考3GPP TS 27.007</td><td></td></tr></table>

# 参数

<table><tr><td>&lt;reporting&gt;</td><td>整型。是否上报时区变化。</td></tr><tr><td></td><td>0 不上报</td></tr><tr><td></td><td>1 通过 URC +CTZV: &lt;tz&gt;上报时区变化</td></tr><tr><td></td><td>2 通过 URC +CTZE: &lt;tz&gt;,&lt;dst&gt;,&lt;time&gt;上报扩展时区信息和本地时间</td></tr><tr><td>&lt;tz&gt;</td><td>字符串类型。表示本地时区（以15分钟为单位显示本地时间和GMT时间的差异）与夏令时之和。格式为&quot;±zz&quot;，为两个整型数字的固定宽度。范围：-48~+56。为保证固定宽度，-9~+9之间的数字前加0，例如：&quot;-09&quot;、&quot;+00&quot;、&quot;+09&quot;。</td></tr><tr><td>&lt;dst&gt;</td><td>整型。表示&lt;tz&gt;中是否包括夏令时调整。</td></tr><tr><td></td><td>0 不包括夏令时调整</td></tr><tr><td></td><td>1 包括+1小时（相当于&lt;tz&gt;中的一个小时）的夏令时调整</td></tr><tr><td></td><td>2 包括+2小时（相当于&lt;tz&gt;中的两个小时）的夏令时调整</td></tr><tr><td>&lt;time&gt;</td><td>字符串类型。本地时间。格式：&quot;YYYY/MM/DD,hh:mm:ss&quot;,用于表示年(YYYY)、月(MM)、日(DD)、时(hh)、分(mm)和秒(ss)。传送时区信息时由网络提供该参数值，并URC扩展时区报告中显示。</td></tr><tr><td>&lt;err&gt;</td><td>错误码。参考第12.5章。</td></tr></table>

# 举例

```javascript
AT+CTZR=2 OK AT+CTZR? +CTZR: 2 
```

OK 

+CTZE: "+32",0,"2017/11/04,06:51:13" 

//通过URC上报扩展时区和本地时间。

# 6.8. AT+QLTS 获取通过网络同步的最新时间

该命令用于获取通过网络同步的最新时间。

<table><tr><td colspan="2">AT+QLTS 获取通过网络同步的最新时间</td></tr><tr><td>测试命令
AT+QLTS=?</td><td>响应
+QLTS: (支持的&lt;mode&gt;列表)
OK</td></tr><tr><td>设置命令
AT+QLTS=&lt;mode&gt;</td><td>响应
+QLTS: &lt;time&gt;,&lt;dst&gt;
OK
或者
ERROR
若错误与ME功能相关:
+CME ERROR: &lt;err&gt;</td></tr><tr><td>执行命令
AT+QLTS</td><td>响应
+QLTS: &lt;time&gt;,&lt;dst&gt;
OK</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>-</td></tr></table>

# 参数

<table><tr><td>&lt;mode&gt;</td><td>整型。查询网络时间模式。</td></tr><tr><td></td><td>0 查询通过网络同步的最新时间</td></tr><tr><td></td><td>1 查询通过网络同步的最新时间计算出的当前GMT时间</td></tr><tr><td></td><td>2 查询通过网络同步的最新时间计算出的当前本地时间</td></tr><tr><td>&lt;time&gt;</td><td>字符串类型。格式为&quot;yyyy/MM/dd,hh:mm:ss±zz&quot;,用于表示年(yyyy),月(MM),日(dd),时(hh),分(mm),秒(ss),时区(zz,该字段以15分钟为单位显示本地时间和GMT时间的差异;范围:-48~+48)。例如:2004年5月6日22:10:00,GMT时间加2小时等于&quot;2004/05/06,22:10:00+08&quot;。</td></tr><tr><td>&lt;dst&gt;</td><td>夏令时。</td></tr></table>

<err> 

错误码。参考第12.5 章。

# 备注

若时间未通过网络同步，执行该命令后返回不带时间的字符串+QLTS: ""。

# 举例

```txt
AT+QLTS=? //查询支持的网络时间模式。  
+QLTS: (0-2)  
OK  
AT+QLTS //查询通过网络同步的最新时间。  
+QLTS: "2019/01/13,03:40:48+32,0"  
OK  
AT+QLTS=0 //查询通过网络同步的最新时间，功能同执行命令 AT+QLTS 一致。  
+QLTS: "2019/01/13,03:40:48+32,0"  
OK  
AT+QLTS=1 //查询通过网络同步的最新时间计算出的当前 GMT 时间。  
+QLTS: "2019/01/13,03:41:22+32,0"  
OK  
AT+QLTS=2 //查询通过网络同步的最新时间计算出的当前本地时间。  
+QLTS: "2019/01/13,11:41:23+32,0"  
OK
```

# 6.9. AT+QNWINFO 查询网络信息

该命令用于查询网络信息，例如选择的网络制式、运营商以及选择的频段。


AT+QNWINFO 查询网络信息


<table><tr><td>测试命令
AT+QNINFO=?</td><td>响应
OK</td></tr><tr><td>执行命令
AT+QNINFO</td><td>响应
+QNINFO: &lt;AcT&gt;,&lt;oper&gt;,&lt;band&gt;,&lt;channel&gt;OK</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr></table>

特性说明

# 参数

```txt
<AcT> 字符串类型。选择的网络制式。"NONE" "GSM" "GPRS" "EDGE" "WCDMA" "HSDPA" "HSUPA" "HSPA+" "TDD LTE" "FDD LTE" <oper> 字符串类型。数字格式运营商名称。<band> 字符串类型。选择的频段。"GSM 1800" "GSM 900" "WCDMA 2100" "WCDMA 850" "WCDMA 900" "LTE BAND 1" "LTE BAND 3" "LTE BAND 5" "LTE BAND 7" "LTE BAND 8" "LTE BAND 20" "LTE BAND 28" "LTE BAND 34" "LTE BAND 38" "LTE BAND 39" "LTE BAND 40" "LTE BAND 41" 整型。信道ID。
```

# 举例

```csv
AT+QNWINFO=? OK AT+QNWINFO +QNWINFO:"FDDLTE",46001,"LTE BAND 3",1650 
```

OK 

# 7 呼叫相关命令

# 备注

部分软件版本不支持呼叫相关命令，详情请咨询移远通信技术支持。

# 7.1. ATA 呼叫应答

该命令用于连接模块以应答由 URC RING 指示的语音来电或者数据来电。执行该命令后，MT 发送摘机信号到远程站。


ATA 呼叫应答


<table><tr><td>执行命令
ATA</td><td>响应
若数据拨号并成功建立连接:
CONNECTtext
此时TA切换到数据模式
仅当ATX(value)设置的(value)大于0时,返回
CONNECTtext。
TA切换到命令模式并呼叫释放:
OK
若语音拨号并成功建立连接:
OK
若不能建立连接:
NO CARRIER</td></tr><tr><td>最大响应时间</td><td>90秒,取决于网络状态</td></tr><tr><td>特性说明</td><td>-</td></tr><tr><td>参考
V.25ter</td><td></td></tr></table>

# 备注

1. ATA 操作忽略同一行命令中其他命令。

2. 若在执行 ATA 过程中收到字符，该命令可能被终止执行。但是在建立连接的某些状态（如：握手状态），该命令不会被中止执行。

3. 请参考第 2.20 章的 ATX。

# 举例

```txt
RING //语音来电  
AT+CLCC  
+CLCC: 1,0,0,1,0,"",128 //LTE模式下PS呼叫  
AT+CLCC  
+CLCC: 2,1,4,0,0,"02154450290",129 //来电  
OK  
ATA //使用ATA应答此语音呼叫  
OK
```

# 7.2. ATD 发起呼叫

该命令用于建立语音或数据主叫，还可以用于控制补充业务。

# ATD 发起呼叫

执行命令

ATD<n>[<mgsm>][;] 

响应

若无拨号音且设置ATX2或者ATX4：

NO DIAL TONE 

若遇忙占线且设置ATX3或者ATX4：

BUSY 

若连接未成功建立：

NO CARRIER 

若成功发起非语音呼叫：

CONNECT<text> 

TA切换为数据模式。

仅当 ATX<value>设置的<value>大于 0 时，返回<text>。

呼叫释放后 MT返回命令模式：

OK 

<table><tr><td></td><td>若成功发起语音呼叫: OK</td></tr><tr><td>最大响应时间</td><td>5秒，取决于网络状态（AT+COLP=0）</td></tr><tr><td>特性说明</td><td>-</td></tr><tr><td>参考 V.25ter</td><td></td></tr></table>

# 参数

```txt
< n> 拨号位字符串和 V.25ter 中可选的拨号修饰符。拨号位：0-9，\*，#，+，A，B，C以下V.25ter拨号修饰符可忽略：，（逗号），T，P，！，W，@<mgsm> 字符串类型。GSM 修饰符。I 激活CLIR（主叫用户不允许在被叫用户话机上显示自己的电话号码）i 禁止CLIR（主叫用户允许在被叫用户话机上显示自己的电话号码）G 仅为本次呼叫激活闭合用户组请求g 仅为本次呼叫去激活闭合用户组请求</;> 仅在建立语音呼叫时可用，呼叫结束后返回至命令状态。
```

# 备注

1. 若在执行ATD过程中收到ATH或某一字符，该命令可能被终止执行。但是在建立连接的某些状态（如：握手状态），该命令不会被中止执行。

2. <mgsm>=I/i 仅适用于拨号字符中无"*"或"#"的情况。

3. 关于结果码的设置和呼叫监控参数的详细介绍，详情参考 ATX；

4. 使用ATD拨号后响应：

对于语音呼叫，可设置两种不同的响应模式：

⚫ 拨号完成后或者在呼叫建立成功后，TA 立即返回 OK。此设置由AT+COLP控制。

出厂默认设置为 $\mathsf { A T } + \mathsf { C O L P } { = } 0$ ，即拨号完成后，TA立即返回OK。否则TA 返回 OK、BUSY、NO DIAL TONE 或 NO CARRIER。

5. 在一个已激活的语音呼叫中，使用ATD：

当已有一个已激活的语音呼叫，用户发起第二个语音呼叫时，第一个语音呼叫将自动设置为呼叫保持状态。

⚫ 所有呼叫的当前状态均可随时使用 $_ { \mathsf { A T } + \mathsf { C L C C } }$ 进行查询。

# 举例

```txt
ATD10086; OK 
```

//拨号

# 7.3. AT+COLP 被叫线路识别显示

建立主叫后，该命令启用或禁用主叫方获取被叫方身份，详情可参考GSM/UMTS补充业务COLP（被叫线路识别提示）。MT 启用或禁用在 TE 显示 COL（被叫线路），对网络中补充业务 COLR 的执行没有影响。

在任何+CR或V.25ter响应之前，TA 向TE 返回中间结果码 OK。

<table><tr><td colspan="2">AT+COLP 被叫线路识别显示</td></tr><tr><td rowspan="2">测试命令
AT+COLP=?</td><td>响应
+COLP: (支持的&lt;n&gt;列表)</td></tr><tr><td>OK</td></tr><tr><td rowspan="2">查询命令
AT+COLP?</td><td>响应
+COLP: &lt;n&gt;,&lt;m&gt;</td></tr><tr><td>OK</td></tr><tr><td>设置命令
AT+COLP=[&lt;n&gt;]</td><td>响应
OK</td></tr><tr><td>最大响应时间</td><td>15秒,取决于网络状态</td></tr><tr><td>特性说明</td><td>该命令立即生效;
参数配置不保存。</td></tr><tr><td>参考
3GPP TS 27.007</td><td></td></tr></table>

# 参数

<table><tr><td colspan="2">整型。禁用/启用在TA中显示结果码。</td></tr><tr><td>0</td><td>禁用</td></tr><tr><td>1</td><td>启用</td></tr><tr><td colspan="2">整型。是否在网络中提供用户COLP业务。</td></tr><tr><td>0</td><td>不提供COLP业务</td></tr><tr><td>1</td><td>提供COLP业务</td></tr><tr><td>2</td><td>未知（如：无网络等）</td></tr><tr><td colspan="2">字符串类型。电话号码，格式由(type)指定。</td></tr><tr><td colspan="2">整型。八位字节地址类型（参考3GPP TS 24.008第10.5.4.7章节）。</td></tr><tr><td>128</td><td>未知类型（号码长度为0）</td></tr><tr><td>129</td><td>未知类型（ISDN格式）</td></tr><tr><td>145</td><td>国际号码类型（ISDN格式）</td></tr><tr><td colspan="2">字符串类型。子地址，格式由(type)指定。</td></tr><tr><td colspan="2">整型。八位字节的子地址类型。（参考3GPP TS 24.008第10.5.4.8章节）</td></tr><tr><td colspan="2">字符串类型。可选参数，以字母数字表示，对应人在电话号码簿中的位置。</td></tr></table>

# 备注

中间结果码：

使能结果码（ $\mathbf { \sin > = } 1$ ）且被叫方允许后，响应 $+ { \mathsf { C R } }$ 和V.25ter之前，将返回如下中间结果码：

```txt
+COLP: <number>,<type>,[<subaddr>],[<satype>],[<alpha>] 
```

# 举例

```csv
AT+CPBW=1,"02151082965",129,"QUECTEL" OK   
AT+COLP=1   
OK   
ATD02151082965; +COLP:"02151082965",129,,,"QUECTEL" OK 
```

# 7.4. ATH 挂断现有连接

该命令用于断开当前数据通话或语音通话，即本地TE从命令行断开并终止通话。也可使用AT+CHUP挂断语音通话。


ATH 挂断现有连接


<table><tr><td>执行命令</td><td>响应</td></tr><tr><td>ATH[n]</td><td>OK</td></tr><tr><td>最大响应时间</td><td>90秒，取决于网络状态</td></tr><tr><td>特性说明</td><td>-</td></tr><tr><td>参考</td><td></td></tr><tr><td>V.25ter</td><td></td></tr></table>

# 参数

<n> 整型。

0 从命令行断开现有所有通话并终止通话

# 7.5. AT+CHUP 挂断语音通话

该命令用于取消所有活跃、等待、保持状态的语音通话。若需断开数据通话，需使用ATH。

<table><tr><td colspan="2">AT+CHUP 挂断语音通话</td></tr><tr><td>测试命令</td><td>响应</td></tr><tr><td>AT+CHUP=?</td><td>OK</td></tr><tr><td>执行命令</td><td>响应</td></tr><tr><td>AT+CHUP</td><td>OK
或者
ERROR</td></tr><tr><td>最大响应时间</td><td>90秒，取决于网络状态</td></tr><tr><td>特性说明</td><td>-</td></tr><tr><td>参考
3GPP 27.007</td><td></td></tr></table>

# 举例

<table><tr><td>RING</td><td>//来电</td></tr><tr><td>AT+CHUP</td><td>//挂断通话</td></tr><tr><td>OK</td><td></td></tr></table>

# 7.6. +++ 从数据模式切换至命令模式

该命令仅在TA处于数据模式时可用。+++字符使TA取消AT接口上的数据流并切换到命令模式。这样可以在保持与远程服务器的数据连接或 GPRS连接的同时输入AT命令。

<table><tr><td colspan="2">+++ 从数据模式切换至命令模式</td></tr><tr><td>执行命令</td><td>响应</td></tr><tr><td>+++</td><td>OK</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>-</td></tr><tr><td>参考</td><td></td></tr><tr><td>V.25ter</td><td></td></tr></table>

# 备注

1. 为防止 $ +$ 转义序列被误解为数据，应遵循以下规则：

1) 输入 $\left. + + + \right.$ 前1 秒内请勿输入任何字符。

2) 1 秒钟内输入 $\left. + + + \right.$ ，在此时间内不能输入其他字符。

3) 输入 $\left. + + + \right.$ 后1 秒钟内请勿输入任何字符。

4) 成功切换到命令模式；否则，返回步骤1)。

2. 如需从命令模式切换至数据模式，请输入ATO。

3. 切换为命令模式的另一种方法是通过更改DTR 电平，有关详细信息，参见AT&D。

# 7.7. ATO 从命令模式切换至数据模式

该命令用于恢复连接，并从命令模式切换回数据模式。

<table><tr><td colspan="2">ATO 从命令模式切换至数据模式</td></tr><tr><td rowspan="2">执行命令
ATO[n]</td><td>响应
恢复连接失败:
NO CARRIER</td></tr><tr><td>恢复连接成功，TA从命令模式返回至数据模式：
CONNECT &lt;text&gt;</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>-</td></tr><tr><td>参考
V.25ter</td><td></td></tr></table>

# 参数

<n> 整型。

0 从命令模式切换回数据模式

# 备注

当 TA 成功从命令模式切换至数据模式时，将返回 CONNECT <text>。请注意，仅当 ATX<value>的参数值<value>大于 0 时，才输出<text>。

# 7.8. ATS0 设置自动应答前振铃次数

该命令用于设置来电的自动应答前振铃次数。

# ATS0 设置自动应答前振铃次数

查询命令

ATS0? 

响应

<n> 

<table><tr><td></td><td>OK</td></tr><tr><td>设置命令</td><td>响应</td></tr><tr><td>ATS0=&lt;n&gt;</td><td>OK</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>该命令立即生效。
需执行AT&amp;W保存参数配置。</td></tr><tr><td>参考</td><td></td></tr><tr><td>V.25ter</td><td></td></tr></table>

# 参数

<n> 整型。设置来电的自动应答前的振铃次数。

0 禁用自动应答

1~255 达到指定的振铃次数后，启用自动应答

# 备注

1. 若<n>值设置过高，呼叫方可能在呼叫被自动应答前停止呼叫。

2. VoLTE 通话中，仅支持 $\scriptstyle \mathtt { < n > = 0 }$ 。

# 举例

```txt
ATS0=3 //设置三次振铃后自动接听 OK  
RING //呼叫进入  
RING  
RING //振铃3次后自动应答呼叫
```

# 7.9. AT+CLCC 查询当前 ME 呼叫

该命令用于查询所有当前呼叫。若命令成功但无呼叫，将不会有信息发送到TE，只返回 OK。


AT+CLCC 查询当前 ME 呼叫


<table><tr><td>测试命令</td><td>响应</td></tr><tr><td>AT+CLCC=?</td><td>OK</td></tr><tr><td>执行命令</td><td>响应</td></tr><tr><td>AT+CLCC</td><td>[+CLCC: &lt;id1&gt;,&lt;dir&gt;,&lt;stat&gt;,&lt;mode&gt;,&lt;mpty&gt;[,&lt;number&gt;</td></tr><tr><td></td><td>[type][,alpha]][+CLCC: &lt;id2&gt;,&lt;dir&gt;,&lt;mode&gt;,&lt;mpty&gt;[,number&gt;,&lt;type&gt;[,alpha]][...]OK若错误与ME功能相关:+CME ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>-</td></tr></table>

# 参数

<table><tr><td>&lt;idx&gt;</td><td>整型。呼叫识别号（请参考3GPP TS 22.030 subclause 4.5.5.1）。</td></tr><tr><td>&lt;dir&gt;</td><td>整型。</td></tr><tr><td></td><td>0 主叫（MO）</td></tr><tr><td></td><td>1 被叫（MT）</td></tr><tr><td>&lt;stat&gt;</td><td>整型。呼叫状态。</td></tr><tr><td></td><td>0 激活状态</td></tr><tr><td></td><td>1 呼叫保持状态</td></tr><tr><td></td><td>2 主叫，拨号状态</td></tr><tr><td></td><td>3 主叫，回铃音状态</td></tr><tr><td></td><td>4 被叫，来电状态</td></tr><tr><td></td><td>5 被叫，呼叫等待状态</td></tr><tr><td>&lt;mode&gt;</td><td>整型。承载/呼叫服务。</td></tr><tr><td></td><td>0 语音呼叫</td></tr><tr><td></td><td>1 数据呼叫</td></tr><tr><td></td><td>2 传真</td></tr><tr><td>&lt;mpty&gt;</td><td>整型。</td></tr><tr><td></td><td>0 不在多方通话中</td></tr><tr><td></td><td>1 在多方通话中</td></tr><tr><td>&lt;number&gt;</td><td>字符串类型。由(type&gt;规定电话号码格式。</td></tr><tr><td>&lt;type&gt;</td><td>整型。八位字节的地址类型（请参考3GPP TS 24.008 subclause 10.5.4.7）。通常有如下取值：</td></tr><tr><td></td><td>129 未知类型</td></tr><tr><td></td><td>145 国际号码（以“+”开头）</td></tr><tr><td></td><td>161 国家号码</td></tr><tr><td>&lt;alpha&gt;</td><td>字母数字格式的(number&gt;，与电话簿中的条目相对应。</td></tr><tr><td>&lt;err&gt;</td><td>错误码。参考第12.5章。</td></tr></table>

# 举例

```csv
ATD10086; //发起通话 OK  
AT+CLCC  
+CLCC: 1,0,0,1,0,"",128 //LTE模式下的PS通话  
+CLCC: 2,0,0,0,0,"10086",129 //发起通话且通话已被接听 OK
```

# 7.10. AT^DSCI 指示呼叫状态

该命令用于配置是否使用URC DSCI指示呼叫状态。

<table><tr><td colspan="2">AT^DSCI 指示呼叫状态</td></tr><tr><td rowspan="2">测试命令
AT^DSCI=?</td><td>响应
^DSCI: (支持的&lt;n&gt;列表)</td></tr><tr><td>OK</td></tr><tr><td rowspan="2">查询命令
AT^DSCI?</td><td>响应
^DSCI: &lt;n&gt;</td></tr><tr><td>OK</td></tr><tr><td>设置命令
AT^DSCI=&lt;n&gt;</td><td>响应
OK</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>该命令立即生效;
参数配置不保存。</td></tr></table>

# 参数

```txt
整型。配置是否通过URC DSCI上报呼叫状态。0 禁用1 启用整型。呼叫ID。整型。呼叫方向。0 主叫（MO）1 被叫（MT）整型。呼叫状态。1 CALL_LOCAL_HOLD 呼叫本地保持2 CALL ORIGINAL 呼叫发起
```

<table><tr><td></td><td>3 CALLConnect</td><td>呼叫连接</td></tr><tr><td></td><td>4 CALL_INCOMING</td><td>呼叫接入</td></tr><tr><td></td><td>5 CALL_WAITING</td><td>呼叫等待</td></tr><tr><td></td><td>6 CALL_END</td><td>呼叫结束</td></tr><tr><td></td><td>7 CALL_ALERTING</td><td>呼叫提醒</td></tr><tr><td>(type&gt;</td><td colspan="2">整型。呼叫类型。</td></tr><tr><td></td><td colspan="2">0 语音呼叫</td></tr><tr><td></td><td colspan="2">1 PS呼叫</td></tr><tr><td>(number&gt;</td><td colspan="2">字符串类型。手机号码。</td></tr><tr><td>&lt;num_type&gt;</td><td colspan="2">手机号码类型。</td></tr></table>

# 备注

若启用通过 URC DSCI 上报呼叫状态（ $\mathbf { \ c n > = } 1$ ），将上报 URC ^DSCI: <id>,<dir>,<stat>,<type>,<number>,<num_type>。

# 举例

<table><tr><td colspan="2">//拨号</td></tr><tr><td>AT^DSCI=1</td><td>//启用 URC DSCI 上报呼叫状态。</td></tr><tr><td>OK</td><td></td></tr><tr><td>ATD10086;</td><td>//拨打 10086。</td></tr><tr><td>OK</td><td></td></tr><tr><td>^DSCI: 1,0,2,0,10086,129</td><td>//发起语音呼叫。</td></tr><tr><td>^DSCI: 1,0,7,0,10086,129</td><td>//呼叫提醒。</td></tr><tr><td>^DSCI: 1,0,3,0,10086,129</td><td>//呼叫连接成功。</td></tr><tr><td>ATH</td><td></td></tr><tr><td>OK</td><td></td></tr><tr><td>^DSCI: 1,0,6,0,10086,129</td><td>//呼叫结束。</td></tr><tr><td>//来电</td><td></td></tr><tr><td>RING</td><td></td></tr><tr><td>^DSCI: 1,1,4,0,13022100000,129</td><td>//新呼叫接入。</td></tr><tr><td>RING</td><td></td></tr><tr><td>^DSCI: 1,1,6,0,13022100000,129</td><td>//呼叫结束。</td></tr></table>

NO CARRIER 

# 8 电话本相关命令

# 8.1. AT+CNUM 查询本机号码

该命令用于读取(U)SIM卡中所有本机号码记录。

<table><tr><td colspan="2">AT+CNUM 查询本机号码</td></tr><tr><td>测试命令</td><td>响应</td></tr><tr><td>AT+CNUM=?</td><td>OK</td></tr><tr><td>执行命令</td><td>响应</td></tr><tr><td rowspan="7">AT+CNUM</td><td>[+CNUM: [&lt;alpha&gt;],&lt;number&gt;,&lt;type&gt;]</td></tr><tr><td>[+CNUM: [&lt;alpha&gt;],&lt;number&gt;,&lt;type&gt;]</td></tr><tr><td>OK</td></tr><tr><td>或者</td></tr><tr><td>ERROR</td></tr><tr><td>若错误与ME功能相关:</td></tr><tr><td>+CME ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>-</td></tr><tr><td>参考</td><td></td></tr><tr><td>3GPP 27.007</td><td></td></tr></table>

# 参数

<table><tr><td>&lt;alpha&gt;</td><td>字符串类型。与 &lt;number&gt; 相关联，使用的字符集应为 AT+CSCS 设置的字符集。</td></tr><tr><td>&lt;number&gt;</td><td>字符串类型。电话号码。格式由 &lt;type&gt; 决定。</td></tr><tr><td>&lt;style&gt;</td><td>整型。八位字节的地址类型（请参考 3GPP TS 24.008 subclause 10.5.4.7）。通常有如下取值：</td></tr><tr><td></td><td>129 未知类型（ISDN 格式）</td></tr><tr><td></td><td>145 国际号码（ISDN 格式）</td></tr><tr><td></td><td>161 国家号码</td></tr><tr><td>&lt;err&gt;</td><td>错误码。参考第 12.5 章。</td></tr></table>

# 8.2. AT+CPBF 搜索电话本

该命令用于搜索由AT+CPBS设置的当前电话本储存器中与<findtext>匹配的条目，返回的所有条目以字母数字顺序排列。

<table><tr><td colspan="2">AT+CPBF 搜索电话本</td></tr><tr><td>测试命令
AT+CPBF=?</td><td>响应
+CPBF: &lt;nlength&gt;,&lt;tlength&gt;OK</td></tr><tr><td>设置命令
AT+CPBF=&lt;findtext&gt;</td><td>响应
[+CPBF: &lt;index&gt;,&lt;number&gt;,&lt;type&gt;,&lt;text&gt;] [...]
OK
或者
ERROR
若错误与 ME 功能相关:
+CME ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>取决于电话本条目数量。</td></tr><tr><td>特性说明</td><td>-</td></tr><tr><td>参考
3GPP 27.007</td><td></td></tr></table>

# 参数

<table><tr><td>&lt;length&gt;</td><td>整型。&lt;number&gt;的最大长度。</td></tr><tr><td>&lt;length&gt;</td><td>整型。&lt;text&gt;的最大长度。</td></tr><tr><td>&lt;findtext&gt;</td><td>字符串类型。该字段以&lt;length&gt;为最大长度，字符集由AT+CSCS设置。</td></tr><tr><td>(index&gt;</td><td>整型。电话号码在存储器中的位置。</td></tr><tr><td>&lt;number&gt;</td><td>字符串类型。电话号码格式，由决议决定。</td></tr><tr><td>(type&gt;</td><td>整型。八位字节的地址类型（请参考3GPP TS 24.008 subclause 10.5.4.7）。通常有如下取值：</td></tr><tr><td></td><td>129 未知类型（ISDN格式）</td></tr><tr><td></td><td>145 国际号码（ISDN格式）</td></tr><tr><td></td><td>161 国家号码</td></tr><tr><td>&lt;text&gt;</td><td>字符串类型。该字段以&lt;length&gt;为最大长度，字符集由AT+CSCS设置。</td></tr><tr><td>&lt;err&gt;</td><td>错误码。参考第12.5章。</td></tr></table>

# 备注

部分软件版本不支持该命令，详情请咨询移远通信技术支持。

# 8.3. AT+CPBR 读取电话本条目

该命令用于读取由 AT+CPBS 设置的当前电话本存储器中位于<index1>与<index2>之间的电话本条目。如果只输入<index1>，则只返回在<index1>位置的电话本条目。

<table><tr><td colspan="2">AT+CPBR 读取电话本条目</td></tr><tr><td>测试命令
AT+CPBR=?</td><td>响应
+CPBR: (支持的(index&gt;列表),&lt;nlength&gt;,&lt;tlength&gt;OK</td></tr><tr><td>设置命令
AT+CPBR=&lt;index1&gt;[,&lt;index2&gt;]</td><td>响应
+CPBR: &lt;index1&gt;,&lt;number&gt;,&lt;type&gt;,&lt;text&gt;[+CPBR: &lt;index2&gt;,&lt;number&gt;,&lt;type&gt;,&lt;text]...]]OK或者ERROR若错误与ME功能相关:
+CME ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>取决于电话本条目数量。</td></tr><tr><td>特性说明</td><td>-</td></tr><tr><td>参考
3GPP 27.007</td><td></td></tr></table>

# 参数

```txt
<index> 整型。电话本存储器位置索引号。  
<number> 字符串类型。电话号码格式，由<type>决定。  
<nlength> 整型。<number>的最大长度。  
<thickness> 整型。<text>的最大长度。  
(index1> 整型。需读取的电话号码在存储器中的起始位置。  
(index2> 整型。需读取的电话号码在存储器中的终止位置。  
(type> 整型。八位字节的地址类型（请参考3GPP TS 24.008 subclause 10.5.4.7)。通常有如下
```

<table><tr><td></td><td colspan="2">取值:</td></tr><tr><td></td><td>129</td><td>未知类型（ISDN格式）</td></tr><tr><td></td><td>145</td><td>国际号码（ISDN格式）</td></tr><tr><td></td><td>161</td><td>国家号码</td></tr><tr><td>&lt;text&gt;</td><td colspan="2">字符串类型。该字段以&lt;thickness&gt;为最大长度，字符集由AT+CSCS设置。</td></tr><tr><td>&lt;err&gt;</td><td colspan="2">错误码。参考第12.5章。</td></tr></table>

# 备注

部分软件版本不支持该命令，详情请咨询移远通信技术支持。

# 8.4. AT+CPBS 设置电话本存储器

该命令用于设置电话本存储器，使用其他电话本相关命令时也会使用该存储器。查询命令返回当前选择的存储器类型、当前已使用存储位置数量和存储器位置总数。测试命令返回命令支持的参数范围。

<table><tr><td colspan="2">AT+CPBS 设置电话本存储器</td></tr><tr><td>测试命令
AT+CPBS=?</td><td>响应
+CPBS: (支持的&lt;storage&gt;列表)</td></tr><tr><td></td><td>OK
或者
ERROR</td></tr><tr><td></td><td>若错误与 ME 功能相关:
+CME ERROR: &lt;err&gt;</td></tr><tr><td>查询命令
AT+CPBS?</td><td>响应
+CPBS: &lt;storage&gt;,&lt;used&gt;,&lt;total&gt;</td></tr><tr><td></td><td>OK
或者
ERROR</td></tr><tr><td></td><td>若错误与 ME 功能相关:
+CME ERROR: &lt;err&gt;</td></tr><tr><td>设置命令
AT+CPBS=&lt;storage&gt;</td><td>响应
OK
或者
ERROR</td></tr><tr><td></td><td>若错误与ME功能相关:
+CME ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>-</td></tr><tr><td>参数
3GPP 27.007</td><td></td></tr></table>

# 参数

```txt
<storage>字符串类型。电话本存储器。"SM"(U)SIM电话本"DC"已拨号码（可能不适用于AT+CPBW)"FD"(U)SIM卡固定拨号电话本（AT+CPBW操作需要PIN2码)"LD"(U)SIM卡最后拨号电话本（可能不适用于AT+CPBW)"EN"(U)SIM卡或ME紧急呼叫号码（可能不适用于AT+CPBW)"ON"(U)SIM卡本机号码列表（MSISDN)"AP"设置的应用电话簿。若已存在USIM应用程序的UICC，则选择ADFUSIM下的应用程序电话簿DFPHONEBOOK。"SDN"服务拨号整型。当前存储器中已用的存储单元。整型。当前存储器中总计的存储单元。<err>错误码。参考第12.5章。
```

# 备注

部分软件版本不支持该命令，详情请咨询移远通信技术支持。

# 8.5. AT+CPBW 写入电话本

该命令用于在由AT+CPBS 设置的当前存储器指定位置<index>中添加或删除电话条目。

<table><tr><td colspan="2">AT+CPBW 写入电话本</td></tr><tr><td>测试命令</td><td>响应</td></tr><tr><td>AT+CPBW=?</td><td>+CPBW: (支持的&lt;index&gt;列表),&lt;nlength&gt;,(支持的(type)列表),&lt;tlength&gt;</td></tr><tr><td></td><td>OK</td></tr><tr><td></td><td>或者</td></tr><tr><td></td><td>ERROR</td></tr><tr><td></td><td>若错误与ME功能相关:
+CME ERROR: &lt;err&gt;</td></tr><tr><td rowspan="2">设置命令
AT+CPBW=[&lt;index&gt;][],&lt;number&gt;[,&lt;type&gt;[,&lt;text]]]</td><td>响应
OK
或者
ERROR</td></tr><tr><td>若错误与ME功能相关:
+CME ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>-</td></tr><tr><td>参考
3GPP 27.007</td><td></td></tr></table>

# 参数

<table><tr><td colspan="2">整型。电话本存储器位置索引号。若未指定该参数，将使用第一个电话本条目。若仅指定了该参数，由该参数指定的电话本条目将被删除。</td></tr><tr><td colspan="2">整型。&lt;number&gt;的最大长度。</td></tr><tr><td colspan="2">整型。&lt;text&gt;的最大长度。</td></tr><tr><td colspan="2">字符串类型。电话号码格式，由(type)决定。</td></tr><tr><td colspan="2">整型。八位字节的地址类型（请参考3GPP TS 24.008 subclause 10.5.4.7）。通常有如下取值：</td></tr><tr><td>129</td><td>未知类型（ISDN格式）</td></tr><tr><td>145</td><td>国际号码（ISDN格式）</td></tr><tr><td>161</td><td>国家号码</td></tr><tr><td colspan="2">字符串类型。该字段以&lt;length&gt;为最大长度，字符集由AT+CSCS设置。</td></tr><tr><td colspan="2">错误码。参考第12.5章。</td></tr></table>

# 备注

部分软件版本不支持该命令，详情请咨询移远通信技术支持。

# 举例

```txt
AT+CSCS="GSM"  
OK  
AT+CPBW=10,"15021012496",129,"QUECTEL" //在位置10添加一条电话条目。  
OK  
AT+CPBR=10 //读取电话本条目。
```

+CPBR: 10,"15021012496",129,"QUECTEL" 

OK 

AT+CPBW=10 

OK 

//删除位置10的电话条目。

# 9 短消息相关命令

# 备注

部分软件版本不支持短消息相关命令，详情请咨询移远通信技术支持。

# 9.1. AT+CSMS 选择短消息服务类型

该命令用于选择短消息服务类型<service>并返回ME 支持的短消息类型。


AT+CSMS 选择短消息服务类型


<table><tr><td>测试命令
AT+CSMS=?</td><td>响应
+CSMS: (支持的.service&gt;列表)
OK</td></tr><tr><td>查询命令
AT+CSMS?</td><td>响应
+CSMS: service&gt;,&lt;mt&gt;,&lt;mo&gt;,&lt;bm&gt;
OK</td></tr><tr><td>设置命令
AT+CSMS=&lt;service&gt;</td><td>响应
+CSMS: &lt;mt&gt;,&lt;mo&gt;,&lt;bm&gt;
OK
若错误与ME功能相关:
+CMS ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>-</td></tr><tr><td>参考
3GPP TS 27.005</td><td></td></tr></table>

# 参数

<table><tr><td>&lt;service&gt;</td><td>整型。短消息服务类型。</td></tr><tr><td></td><td>0 详情参考3GPP TS 23.040和3GPP TS 23.041（SMS的AT命令语法与3GPP TS 27.005 Phase 2 4.7.0版本兼容；支持不需要新命令语法的Phase 2+功能（例如：使用Phase 2+新编码方案修正消息路由）</td></tr><tr><td></td><td>1 详情参考3GPP TS 23.040和3GPP TS 23.041（SMS的AT命令语法与3GPP TS 27.005 Phase 2+版本兼容；设置为1时的要求已在对应命令描述中说明。）</td></tr><tr><td>&lt;mt&gt;</td><td>整型。被叫短消息。</td></tr><tr><td></td><td>0 不支持</td></tr><tr><td></td><td>1 支持</td></tr><tr><td>&lt;mo&gt;</td><td>整型。主叫短消息。</td></tr><tr><td></td><td>0 不支持</td></tr><tr><td></td><td>1 支持</td></tr><tr><td>&lt;bm&gt;</td><td>整型。广播类型短消息。</td></tr><tr><td></td><td>0 不支持</td></tr><tr><td></td><td>1 支持</td></tr><tr><td>&lt;err&gt;</td><td>错误码。参考第12.6章。</td></tr></table>

# 举例

<table><tr><td>AT+CSMS=?</td><td>//列出支持的短消息服务类型</td></tr><tr><td>+CSMS: (0,1)</td><td></td></tr><tr><td>OK</td><td></td></tr><tr><td>AT+CSMS=1</td><td>//设置短消息服务类型为1</td></tr><tr><td>+CSMS: 1,1,1</td><td></td></tr><tr><td>OK</td><td></td></tr><tr><td>AT+CSMS?</td><td>//查询当前短消息服务类型</td></tr><tr><td>+CSMS: 1,1,1,1</td><td></td></tr><tr><td>OK</td><td></td></tr></table>

# 9.2. AT+CMGF 配置短消息模式

该命令用于指定短消息采用的格式。<mode>表示TA-TE之间，读/写短消息时，采用的是文本模式还是 PDU 模式。消息格式可设置为 PDU 模式（使用整个 TP 数据单元）或者文本模式（消息头和消息体分别以不同的参数形式展示）。文本模式通过AT+CSCS 指定的<chset>来告知TA-TE 交互中消息体使用的字符集。

# AT+CMGF 配置短消息模式

<table><tr><td>测试命令
AT+CMGF=?</td><td>响应
+CMGF: (支持的&lt;mode&gt;列表)
OK</td></tr><tr><td>查询命令
AT+CMGF?</td><td>响应
+CMGF: &lt;mode&gt;OK</td></tr><tr><td>设置命令
AT+CMGF[=&lt;mode&gt;]</td><td>响应
OK</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>-</td></tr><tr><td>参考
3GPP TS 27.005</td><td></td></tr></table>

# 参数

<mode> 整型。短消息模式。

0 PDU 模式

1 文本模式

# 9.3. AT+CSCA 设置短消息服务中心地址

该设置命令用于当主动发送短消息后，更新 SMSC（短消息服务中心）地址。在文本模式下，可使用设置命令进行设置。在 PDU 模式下，仅当 SMSC 地址的长度编码为<pdu> $\scriptstyle = 0$ 时，方可使用设置命令进行设置。

# AT+CSCA 设置短消息服务中心地址

<table><tr><td>测试命令
AT+CSCA=?</td><td>响应
OK</td></tr><tr><td rowspan="2">查询命令
AT+CSCA?</td><td>响应
+CSCA: &lt;sca&gt;,&lt;tosca&gt;</td></tr><tr><td>OK</td></tr><tr><td rowspan="2">设置命令
AT+CSCA=&lt;sca&gt;[,&lt;tosca&gt;]</td><td>响应
OK</td></tr><tr><td>若错误与ME功能相关:</td></tr><tr><td></td><td>+CMS ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>-</td></tr><tr><td>参考
3GPP TS 27.005</td><td></td></tr></table>

# 参数

<table><tr><td>&lt;sc&gt;</td><td>字符串类型。短消息服务中心地址。详情参考3GPP TS 24.011 RP SC 地址 Address-Value字段；BCD码（或 GSM 7位默认字母字符）转换为当前选择的 TE 字符集的字符（参考3GPP TS 27.007中AT+CSCS）。地址类型由&lt;tosca&gt;定义。</td></tr><tr><td>&lt;tosca&gt;</td><td>整型。短消息服务中心地址类型。详情参考3GPP TS 24.011 RP SC 地址中八位字节的Type-of-Address（参考&lt;toda&gt;）。</td></tr><tr><td>&lt;err&gt;</td><td>错误码。参考第12.6章。</td></tr></table>

# 举例

<table><tr><td>AT+CSCA=&quot;+8613800210500&quot;,145</td><td>//设置短消息服务中心地址</td></tr><tr><td>OK</td><td></td></tr><tr><td>AT+CSCA?</td><td>//查询短消息服务中心地址</td></tr><tr><td>+CSCA: &quot;+8613800210500&quot;,145</td><td></td></tr><tr><td>OK</td><td></td></tr></table>

# 9.4. AT+CPMS 配置短消息首选存储位置

该命令用于选择查询或配置短消息的存储位置，包括<mem1>、<mem2>和<mem3>。


AT+CPMS 配置短消息首选存储位置


<table><tr><td>测试命令
AT+CPMS=?</td><td>响应
+CPMS: (支持的.mem1&gt;列表),(支持的.mem2&gt;列表),(支持的.mem3&gt;列表)
OK</td></tr><tr><td>查询命令
AT+CPMS?</td><td>响应
+CPMS: &lt;mem1&gt;,&lt;used1&gt;,&lt;total1&gt;,&lt;mem2&gt;,&lt;used2&gt;,&lt;total2&gt;,&lt;mem3&gt;,&lt;used3&gt;,&lt;total3&gt;OK</td></tr><tr><td>设置命令
AT+CPMS=&lt;mem1&gt;[,&lt;mem2&gt;[,&lt;mem 3&gt;]]</td><td>响应
+CPMS: &lt;used1&gt;,&lt;total1&gt;,&lt;used2&gt;,&lt;total2&gt;,&lt;used3&gt;,&lt;t
otal3&gt;
OK
若错误与ME功能相关:
+CMS ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>-</td></tr><tr><td>参考
3GPP TS 27.005</td><td></td></tr></table>

# 参数

```txt
<mem1> 字符串类型。用于读取和删除短消息的存储器。
"SM" (U)SIM卡
"ME" 移动设备
<mem2> 字符串类型。用于写入和发送短消息的存储器。
"SM" (U)SIM卡
"ME" 移动设备
<mem3> 字符串类型。若没有建立到 TE 的路由（参考 AT+CNMI），则接收的短消息存储在该存储器内。
"SM" (U)SIM卡
"ME" 移动设备
<usedx> 整型。<memx>中当前短消息的数量。
<totalx> 整型。<memx>中可存储的短消息的总数量。
<err> 错误码。参考第 12.6 章。
```

# 举例

```txt
AT+CPMS="SM","SM","SM" //将短消息存储器更改为"SM"。  
+CPMS:0,50,0,50,0,50  
OK  
AT+CPMS? //查询当前短消息存储器。  
+CPMS:"SM",0,50,"SM",0,50,"SM",0,50  
OK
```

# 9.5. AT+CMGD 删除短消息

该命令用于从首选存储器<mem1>中删除位于<index>的短消息。若指定<delflag>且不为0，ME 应省略<index>并遵守<delflag>参数规则。

# AT+CMGD 删除短消息

<table><tr><td>测试命令
AT+CMGD=?</td><td>响应
+CMGD: (支持的,index&gt;列表), (支持的&lt;delflag&gt;列表)
OK</td></tr><tr><td rowspan="2">设置命令
AT+CMGD=&lt;index&gt;[,&lt;delflag&gt;]</td><td>响应
OK</td></tr><tr><td>若错误与ME功能相关:
+CMS ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>300毫秒
&lt;delflag&gt;取决于已删除短消息的存储器</td></tr><tr><td>特性说明</td><td>-</td></tr><tr><td>参考
3GPP TS 27.005</td><td></td></tr></table>

# 参数

```txt
整型。相关存储器支持的位置编号。  
整型。  
删除<index>指定的短消息  
1 删除<mem1>存储器中所有的已读短消息  
2 删除<mem1>存储器所有的已读短消息和已发送的短消息  
3 删除<mem1>存储器所有的已读短消息、已发送和未发送的短消息  
4 删除<mem1>存储器所有短消息  
字符串类型。用于读取和删除短消息的存储器。"SM"(U)SIM卡"ME"移动设备  
错误码。参考第12.6章。
```

# 举例

```txt
AT+CMGD=1 //删除存储器中<index>=1的短消息。  
OK  
AT+CMGD=1,4 //删除<mem1>存储器中所有短消息。  
OK
```

# 9.6. AT+CMGL 按状态读取短消息

该命令用于列举出<mem1>中的短消息及其状态。若短消息状态为“REC UNREAD”，则存储器中短消息的状态将变更为“REC READ”。若执行 AT+CMGL 不设置<stat>，模块将上报状态为“REC UNREAD”的短消息列表。

# AT+CMGL 按状态读取短消息

<table><tr><td>测试命令
AT+CMGL=?</td><td>响应
+CMGL: (支持的&lt;stat&gt;列表)
OK</td></tr><tr><td rowspan="6">设置命令
AT+CMGL[=&lt;stat&gt;]</td><td>响应
1) 文本模式 (AT+CMGF=1) 且该命令执行成功:
对于 SMS-SUBMIT 和/或 SMS-DELIVER:
+CMGL: &lt;index&gt;,&lt;stat&gt;,&lt;oa/da&gt;,[&lt;alpha&gt;],[&lt;scts&gt;],[&lt;tooa/toda&gt;,&lt;length&gt;]&lt;CR&gt;&lt;LF&gt;&lt;data&gt;[&lt;CR&gt;&lt;LF&gt;+CMGL: &lt;index&gt;,&lt;stat&gt;,&lt;da/oa&gt;,[&lt;alpha&gt;],[&lt;scts&gt;],[&lt;tooa/toda&gt;,&lt;length&gt;]&lt;CR&gt;&lt;LF&gt;&lt;data&gt;[...]]</td></tr><tr><td>对于 SMS-STATUS-REPORT:
+CMGL: &lt;index&gt;,&lt;stat&gt;,&lt;fo&gt;,&lt;mr&gt;,[&lt;ra&gt;],[&lt;tora&gt;],[&lt;scts&gt;,&lt;dt&gt;,&lt;st&gt;[&lt;CR&gt;&lt;LF&gt;+CMGL: &lt;index&gt;,&lt;stat&gt;,&lt;fo&gt;,&lt;mr&gt;,[&lt;ra&gt;],[&lt;tora&gt;],[&lt;scts&gt;,&lt;dt&gt;,&lt;st&gt;[...]]</td></tr><tr><td>对于 SMS-COMMAND:
+CMGL: &lt;index&gt;,&lt;stat&gt;,&lt;fo&gt;,&lt;ct&gt;[&lt;CR&gt;&lt;LF&gt;+CMGL: &lt;index&gt;,&lt;stat&gt;,&lt;fo&gt;,&lt;ct&gt;[...]]</td></tr><tr><td>对于 CBM 存储:
+CMGL: &lt;index&gt;,&lt;stat&gt;,&lt;sn&gt;,&lt;mid&gt;,&lt;page&gt;,&lt;pages&gt;&lt;CR&gt;&lt;LF&gt;F&gt;&lt;/data&gt;[&lt;CR&gt;&lt;LF&gt;+CMGL: &lt;index&gt;,&lt;stat&gt;,&lt;sn&gt;,&lt;mid&gt;,&lt;page&gt;,&lt;pages&gt;&lt;CR&gt;&lt;/LF&gt;F&gt;&lt;/data&gt;[...]]</td></tr><tr><td>OK</td></tr><tr><td>2) PDU 模式 (AT+CMGF=0) 且该命令执行成功:
+CMGL: &lt;index&gt;,&lt;stat&gt;,[&lt;alpha&gt;],[&lt;length&gt;&lt;CR&gt;&lt;LF&gt;&lt;pdu&gt;[&lt;CR&gt;&lt;LF&gt;+CMGL: &lt;index&gt;,&lt;stat&gt;,[&lt;alpha&gt;],[&lt;length&gt;&lt;CR&gt;&lt;LF&gt;&lt;pdu&gt;[...]]</td></tr><tr><td></td><td>OK
若错误与ME功能相关:
+CMS ERROR: &lt;err&gt;</td></tr><tr><td>执行命令
AT+CMGL</td><td>响应
列举短消息存储器&lt;mem1&gt;的所有已接收但未读的短消息,然后存储器中短消息的状态变更为“REC READ”。</td></tr><tr><td>最大响应时间</td><td>取决于短消息内容的长度和数量
&lt;delflag&gt;取决于列举出的短消息所在的存储器</td></tr><tr><td>特性说明</td><td>-</td></tr><tr><td>参考
3GPP TS 27.005</td><td></td></tr></table>

# 参数

<table><tr><td>&lt;stat&gt;</td><td>1) 文本模式,字符串类型。</td></tr><tr><td></td><td>"REC UNREAD"已接收但未读的短消息</td></tr><tr><td></td><td>"REC READ"已接收且已读的短消息</td></tr><tr><td></td><td>"STO UNSENT"已存储但未发送的短消息</td></tr><tr><td></td><td>"STO SENT"已存储且已发送的短消息</td></tr><tr><td></td><td>"All"所有短消息</td></tr><tr><td></td><td>2) PDU 模式,整型。</td></tr><tr><td></td><td>0已接收但未读的短消息</td></tr><tr><td></td><td>1已接收且已读的短消息</td></tr><tr><td></td><td>2已存储但未发送的短消息</td></tr><tr><td></td><td>3已存储且已发送的短消息</td></tr><tr><td></td><td>4所有短消息</td></tr><tr><td>&lt;index&gt;</td><td>整型。相关存储器支持的位置编号。</td></tr><tr><td>&lt;da&gt;</td><td>字符串类型。目标地址。详情参考 3GPP TS 23.040 中的 TP-Destination-Address Address-Value 字段; BCD 码(或 GSM 7 位默认字母格式的字符)转换为当前选择的 TE 字符集中的字符(详情参考 3GPP TS 27.007 中的 AT+CSCS)。地址类型由定义。</td></tr><tr><td>&lt;oa&gt;</td><td>字符串类型。发送方地址。详情参考 3GPP TS 23.040 中的 TP-Originating-Address Address-Value 字段; BCD 码(或 GSM 7 位默认字母格式的字符)转换为当前选择的 TE 字符集中的字符(详情参考 3GPP TS 27.007 中的 AT+CSCS)。地址类型由定义。</td></tr><tr><td>&lt;alpha&gt;</td><td>字符串类型。字母数字格式的或,对应 MT 电话簿中的条目。该功能的实现按照出厂设定,所使用的字符集应与 AT+CSCS 选择的字符集相同(详情参考 3GPP TS 27.007 中对该命令的定义)。</td></tr><tr><td>&lt;scts&gt;</td><td>字符串类型。短消息服务中心时间戳。详情参考 3GPP TS 23.040 TP-Service-Center-Time-Stamp 中的时间字符。(参见&lt;dt&gt;)</td></tr><tr><td>&lt;toda&gt;</td><td>整型。接收方地址类型。详情参考 3GPP TS 24.011 TP-Recipient-Address 中的八字节 Type-of-Address。</td></tr><tr><td>&lt;tooa&gt;</td><td>整型。发送方地址类型。详情参考 3GPP TS 24.011 TP-Originating-Address 中的八字节 Type-of-Address。(默认值参考Type-of-Address)</td></tr><tr><td>&lt;length&gt;</td><td>整型。短消息长度。文本模式（AT+CMGF=1）下，表示消息体&lt;data&gt;的长度；PDU模式（AT+CMGF=0）下，以八位字节为单位的实际TP数据单元的长度（即RP层的短消息服务中心地址中的八位字符将不计算在该长度内）。</td></tr><tr><td>&lt;data&gt;</td><td>若为短消息，格式参考3GPP TS 23.040 TP-User-Data:1. 若为&lt;dcs&gt;，表示使用3GPP TS 23.038 GSM 7位默认字母，&lt;fo&gt;表示未设置3GPP TS 23.040 TP-User-Data-Header-Indication。2. 若设置TE字符集为非HEX格式（参见3GPP TS 27.007中AT+CSCS），ME/TA根据3GPP TS 27.007中附录A的规则，将GSM字母表转换为当前的TE字符集。3. 若设置TE字符集为HEX格式，ME/TA将GSM 7位默认字母的每个7位字符转换为两个IRA字符的十六进制数字（例如：字符II（GSM 7位默认字母23）表示17（IRA 49和55)）。4. 若&lt;dcs&gt;表示使用8位或UCS2数据编码方案，或者&lt;fo&gt;表示已设置3GPP TS 23.040 TP-User-Data-Header-Indication, ME/TA将每个八位字节转换为两个IRA字符的十六进制数（例如：将整数值为42的八位字节转换为两个字符2A（IRA 50和65）给TE）。若为CBS, 3GPP TS 23.041 CBM文本模式响应中的消息内容；格式:1. 若为&lt;dcs&gt;，表示使用3GPP TS 23.038 GSM 7位默认字母。2. 若设置TE字符集为非HEX格式（参见3GPP TS 27.007中AT+CSCS），ME/TA根据3GPP TS 27.007中附录A的规则，将GSM字母表转换为当前的TE字符集。3. 若设置TE字符集为HEX格式，ME/TA将GSM 7位默认字母的每个7位字符转换为两个IRA字符长的十六进制数字。4. 若&lt;dcs&gt;表示使用8位或UCS2数据编码方案:ME/TA将每个八位字节转换为两个IRA字符长的十六进制数。</td></tr><tr><td>&lt;fo&gt;</td><td>整型。取决于命令或结果码:3GPP TS 23.040 SMS-DELIVER、SMS-SUBMIT（默认值:17）、SMS-STATUS-REPORT或SMS-COMMAND（默认值:2）的第一个八位字节。</td></tr><tr><td>&lt;mr&gt;</td><td>整型。详情参考3GPP TS 23.040 TP-Message-Reference。</td></tr><tr><td>&lt;ra&gt;</td><td>字符串类型。详情参考3GPP TS 23.040 TP-Recipient-Address Address-Value字段;BCD码（或GSM 7位默认字母格式）转换为当前选择的TE字符集字符（详情参考3GPP TS 27.007中的AT+CSCS）。地址类型由&lt;tora&gt;指定。</td></tr><tr><td>&lt;tora&gt;</td><td>整型。详情参考3GPP TS 24.011 TP-Recipient-Address中的八位字节Type-of-Address（默认参考&lt;toda&gt;）。</td></tr><tr><td>&lt;scts&gt;</td><td>时间字符串类型。详情参考3GPP TS 23.040 TP-Service-Centre-Time-Stamp(参见&lt;dt&gt;)。</td></tr><tr><td>&lt;dt&gt;</td><td>时间字符串类型。详情参考3GPP TS 23.040 TP-Discharge-Time。格式为:"yy/MM/dd,hh:mm:ss+zz",格式中的字符依次代表年(后两位)、月、日、时、分、秒、时区。例如:1994年5月6日22:10:00,GMT+2小时用“94/05/06,22:10:00+08”表示。</td></tr><tr><td>&lt;st&gt;</td><td>整型。详情参考3GPP TS 23.040 TP-Status。</td></tr><tr><td>&lt;ct&gt;</td><td>整型。详情参考3GPP TS 23.040 TP-Command-Type（默认为0）。</td></tr><tr><td>&lt;sn&gt;</td><td>整型。详情参考3GPP TS 23.041 CBM序号。</td></tr><tr><td>&lt;mid&gt;</td><td>整型。详情参考3GPP TS 23.041 CBM短消息标识符。</td></tr><tr><td>&lt;page&gt;</td><td>整型。详情参考3GPP TS 23.041 CBM页面参数位4~7。</td></tr><tr><td>&lt;pages&gt;</td><td>整型。详情参考3GPP TS 23.041 CBM页面参数位0~3。</td></tr><tr><td>&lt;pu&gt;</td><td>短消息情况下:3GPP TS 24.011服务中心地址，遵循3GPP TS 23.040TPDU，十六进制格式;ME/TA把TP数据单元中每八位字节转换为包含2个IRA字符的十六进制数字（如:</td></tr></table>

```txt
整数取值为42的八位字节作为两个字符（2A，即IRA50和65）发送给TE）。  
<mem1>字符串类型。用于读取和删除短消息的存储器。"SM"(U)SIM卡"ME"移动设备  
<err>错误码。参考第12.6章。
```

# 举例

```txt
AT+CMGF=1 //设置短消息为文本模式。  
OK  
AT+CMGL="ALL" //列举短消息存储器中的所有短消息。  
+CMGL: 1, "STO UNSENT", "",  
<This is a test from Quectel>  
+CMGL: 2, "STO UNSENT", "",  
<This is a test from Quectel>  
OK
```

# 9.7. AT+CMGR 按照索引读取短消息

该命令用于从存储器<mem1>中读取<index>指定的短消息。若该短消息处于“REC UNREAD”，则存储器中短消息的状态将变更为“REC READ”。

```javascript
AT+CMGR 按照索引读取短消息  
测试命令响应  
AT+CMGR=? OK  
设置命令响应非CDMA模式下：1）文本模式（AT+CMGF=1）且该命令执行成功：对于SMS-DELIVER：+CMGR: <stat>,[alpha],[scts],[tooa],[pi d],<dcs>,<sca>,<tosca>,<length>]<CR><LF><data>OK对于SMS-SUBMIT：+CMGR: <stat>,[alpha][,toda],[pida],[dc s],[vp],[sca],[tosca],[length]]<CR><LF><data>OK对于SMS-STATUS-REPORT:
```

<table><tr><td></td><td>+CMGR: &lt;stat&gt;,&lt;fo&gt;,&lt;mr&gt;,[&lt;ra&gt;],[&lt;tora&gt;],[&lt;scts&gt;,&lt;dt&gt;,&lt;st&gt;</td></tr><tr><td></td><td>OK</td></tr><tr><td></td><td>对于SMS-COMMAND:</td></tr><tr><td></td><td>+CMGR: &lt;stat&gt;,&lt;fo&gt;,&lt;ct&gt;[,&lt;pid&gt;,[&lt;mn&gt;],[&lt;da&gt;],[&lt;toda&gt;],&lt;length&gt;&lt;CR&gt;&lt;LF&gt;&lt;cdata&gt;]</td></tr><tr><td></td><td>OK</td></tr><tr><td></td><td>对于CBM存储:</td></tr><tr><td></td><td>+CMGR: &lt;stat&gt;,&lt;sn&gt;,&lt;mid&gt;,&lt;dcs&gt;,&lt;page&gt;,&lt;pages&gt;&lt;CR&gt;&lt;LF&gt;&lt;data&gt;</td></tr><tr><td></td><td>OK</td></tr><tr><td></td><td>2)PDU模式(AT+CMGF=0)且该命令执行成功:</td></tr><tr><td></td><td>+CMGR: &lt;stat&gt;,[&lt;alpha&gt;],[&lt;length&gt;&lt;CR&gt;&lt;LF&gt;&lt;pdu&gt;</td></tr><tr><td></td><td>OK</td></tr><tr><td></td><td>若错误与ME功能相关:</td></tr><tr><td></td><td>+CMS ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>取决于短消息内容的长度。</td></tr><tr><td>特性说明</td><td>-</td></tr><tr><td>参考</td><td></td></tr><tr><td>3GPP TS 27.005</td><td></td></tr></table>

# 参数

<table><tr><td>&lt;index&gt;</td><td>整型。存储器的位置编号。</td></tr><tr><td>&lt;stat&gt;</td><td>1) 文本模式, 字符串类型。</td></tr><tr><td></td><td>&quot;REC UNREAD&quot; 已接收但未读的短消息</td></tr><tr><td></td><td>&quot;REC READ&quot; 已接收且已读的短消息</td></tr><tr><td></td><td>&quot;STO UNSENT&quot; 已存储但未发送的短消息</td></tr><tr><td></td><td>&quot;STO SENT&quot; 已存储且已发送的短消息</td></tr><tr><td></td><td>&quot;All&quot; 所有短消息</td></tr><tr><td></td><td>2) PDU 模式, 整型。</td></tr><tr><td></td><td>0 已接收但未读的短消息</td></tr><tr><td></td><td>1 已接收且已读的短消息</td></tr><tr><td></td><td>2 已存储但未发送的短消息</td></tr><tr><td></td><td>3 已存储且已发送的短消息</td></tr></table>

<table><tr><td></td><td>4 所有短消息</td></tr><tr><td>&lt;alpha&gt;</td><td>字符串类型。字母数字格式的或&lt;oa&gt;,对应MT电话簿中的条目。该功能的实现按照出厂设定,所使用的字符集应与AT+CSCS选择的字符集相同(详情参考3GPP TS 27.007中对该命令的定义)。</td></tr><tr><td>&lt;da&gt;</td><td>字符串类型。目标地址。详情参考3GPP TS 23.040中的TP-Destination-Address Address-Value字段;BCD码(或GSM 7位默认字母格式的字符)转换为当前选择的TE字符集中的字符(详情参考3GPP TS 27.007中的AT+CSCS)。地址类型由&lt;toda&gt;指定。</td></tr><tr><td>&lt;oa&gt;</td><td>字符串类型。发送方地址。详情参考3GPP TS 23.040中的TP-Originating-Address Address-Value字段;BCD码(GSM 7位默认字母格式的字符)转换为当前选择的TE字符集中的字符(详情参考TS 27.007中的AT+CSCS)。地址类型由&lt;soca&gt;指定。</td></tr><tr><td>&lt;scts&gt;</td><td>字符串类型。短消息服务中心时间戳。详情参考3GPP TS 23.040 TP-Service-Center-Time-Stamp(参见&lt;dt&gt;)。</td></tr><tr><td>&lt;fo&gt;</td><td>整型。第一个八位字节。取决于命令或结果码。详情参考3GPP TS 23.040SMS-DELIVER、SMS-SUBMIT(默认为17)、SMS-STATUS-REPORT或SMS-COMMAND的第一个八位字节。只要输入过一个有效参数值,则该参数后续可省略。</td></tr><tr><td>&lt;pid&gt;</td><td>整型。协议标识符。详情参考3GPP TS 23.040TP-Protocol-Identifier。默认值:0。</td></tr><tr><td>&lt;dcs&gt;</td><td>整型。数据编码方案。取决于命令或结果码。详情参考3GPP TS 23.038短消息数据编码方案(默认值为0)或小区广播数据编码方案。</td></tr><tr><td>&lt;vp&gt;</td><td>整型或时间字符串类型。有效期。取决于SMS-SUBMIT&lt;fo&gt;的设置。详情参考3GPP TS 23.040TP-Validity-Period(参见&lt;dt&gt;)。</td></tr><tr><td>&lt;mn&gt;</td><td>整型。短消息编号。详情参考3GPP TS 23.040TP-Message-Number。</td></tr><tr><td>&lt;mr&gt;</td><td>整型。短消息参考。详情参考3GPP TS 23.040TP-Message-Reference。</td></tr><tr><td>&lt;ra&gt;</td><td>字符串类型。详情参考3GPP TS 23.040TP-Recipient-Address Address-Value字段;BCD码(或GSM 7位默认字母格式)转换为当前选择的TE字符集字符(详情参考AT+CSCS)。地址类型由&lt;tora&gt;指定。</td></tr><tr><td>&lt;tora&gt;</td><td>整型。详情参考3GPP TS 24.011TP-Recipient-Address Type-of-Address(参见&lt;toda&gt;)。</td></tr><tr><td>&lt;toda&gt;</td><td>整型。接收方地址类型。详情参考3GPP TS 24.011TP-Recipient-Address Type-of-Address。</td></tr><tr><td>&lt;tooa&gt;</td><td>整型。发送方地址类型。详情参考3GPP TS 24.011TP-Originating-Address Type-of-Address(默认值参考&lt;toda&gt;)。</td></tr><tr><td>&lt;sca&gt;</td><td>字符串类型。短消息服务中心地址。详情参考3GPP TS 24.011 RP SC地址Address-Value;BCD码(或GSM 7位默认字母格式)转换为当前选择的TE字符集字符(详情参考3GPP TS 27.007中的AT+CSCS)。地址类型由&lt;tosca&gt;指定。</td></tr><tr><td>&lt;tosca&gt;</td><td>整型。短消息服务中心地址类型。详情参考3GPP TS 24.011 RP SC地址Type-of-Address(默认值参考&lt;toda&gt;)。</td></tr><tr><td>&lt;length&gt;</td><td>整型。短消息长度。文本模式(AT+CMGF=1)下,表示消息体 data&gt;(或&lt;cdata&gt;)的长度;PDU模式(AT+CMGF=0)下,以八位字节为单位的实际TP数据单元的长度(即RP层的短消息服务中心地址中的八位字节将不计算在该长度内)。</td></tr><tr><td>&lt;data&gt;</td><td>短消息的文本内容。详情参见第12.8章。</td></tr><tr><td>&lt;pdu&gt;</td><td>短消息情况下:3GPP TS 24.011服务中心地址,遵循3GPP TS 23.040TPDU,十六进制格式:ME/TA把TP数据单元中每八位字节转换为包含2个IRA字符的十六进制数字(如:整数取值为42的八位字节作为两个字符(2A,即IRA 50和65)发送给TE)。</td></tr><tr><td>&lt;dt&gt;</td><td>时间字符串类型。详情参考3GPP TS 23.040TP-Discharge-Time。格式为:"yy/MM/dd,</td></tr><tr><td></td><td>hh:mm:ss+zz",格式中的字符依次代表年(后两位)、月、日、时、分、秒、时区。例如:1994年5月6日22:10:00,GMT+2小时用“94/05/06,22:10:00+08”表示。</td></tr><tr><td>&lt;st&gt;</td><td>整型。详情参考3GPP TS 23.040 TP-Status。</td></tr><tr><td>&lt;ct&gt;</td><td>整型。详情参考3GPP TS 23.040 TP-Command-Type(默认为0)。</td></tr><tr><td>&lt;cdata&gt;</td><td>详情参考3GPP TS 23.040 TP-Command-Data文本模式响应。ME/TA把TP数据单元中每八位字节转换为包含2个IRA字符的十六进制数字(如:整数取值为42的八位字节作为两个字符(2A,即IRA50和65)发送给TE)。</td></tr><tr><td>&lt;sn&gt;</td><td>整型。序号。</td></tr><tr><td>&lt;mid&gt;</td><td>整型。消息标识符。</td></tr><tr><td>&lt;page&gt;</td><td>整型。页面。</td></tr><tr><td>&lt;pages&gt;</td><td>整型。总参数位0~3。</td></tr><tr><td>&lt;mem1&gt;</td><td>字符串类型。用于读取和删除短消息的存储器。"SM" (U)SIM卡"ME" 移动设备</td></tr><tr><td>&lt;err&gt;</td><td>错误码。参考第12.6章。</td></tr></table>

# 举例

```txt
+CMTI:"SM",3 //已收到新短消息，存储在(U)SIM卡<index>为3的位置。  
AT+CSDH=1  
OK  
AT+CMGR=3 //读取短消息。  
+CMGR:"REC UNREAD","+8615021012496","18/12/15,15:06:37+32",145,4,0,0,"+8613800210500",145,27  
<This is a test from Quectel>  
OK
```

# 9.8. AT+CMGS 发送短消息

该命令用于将短消息（SMS-SUBMIT）从TE 发送到网络层。调用设置命令后，返回>后输入待发数据，然后按 Ctrl+Z表示PDU结束并发送短消息。可按ESC取消发送，取消成功也会返回 OK 表示停止发送。发送成功后，将返回短消息参考值<mr>到TE。<mr>可用于根据未经请求的状态结果码识别消息。

# AT+CMGS 发送短消息

<table><tr><td>测试命令</td><td>响应</td></tr><tr><td>AT+CMGS=?</td><td>OK</td></tr><tr><td>设置命令</td><td>响应</td></tr><tr><td>1)文本模式(AT+CMGF=1):</td><td></td></tr><tr><td>AT+CMGS=&lt;da&gt;[,&lt;todao&gt;]&lt;CR&gt;</td><td>1)文本模式(AT+CMGF=1)且发送成功:</td></tr><tr><td>输入文本</td><td>+CMGS: &lt;mr&gt;</td></tr></table>

<table><tr><td>Ctrl+Z发送/ESC取消发送
2)PDU模式(AT+CMGF=0): 
AT+CMGS=&lt;length&gt;&lt;CR&gt; 
指定PDU
Ctrl+Z发送/ESC取消发送</td><td>OK
2)PDU模式(AT+CMGF=0)且发送成功:
+CMGS: &lt;mr&gt;
OK
若错误与ME功能相关:
+CMS ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>120秒,取决于网络状态</td></tr><tr><td>特性说明</td><td>-</td></tr><tr><td>参考
3GPP TS 27.005</td><td></td></tr></table>

# 参数

<table><tr><td>&lt;da&gt;</td><td>字符串类型。目标地址。详情参考3GPP TS 23.040 TP-Destination-Address Address-Value字段；BCD码（或GSM 7位默认字母格式的字符）转换为当前选择的TE字符集中的字符（详情参考3GPP TS 27.007中的AT+CSCS）。地址类型由&lt;tod&gt;定义。</td></tr><tr><td>&lt;tod&gt;</td><td>整型。目标地址类型。详情参考3GPP TS 24.011 TP-Destination-Address Type-of-Address。</td></tr><tr><td>&lt;length&gt;</td><td>整型。消息体长度。</td></tr><tr><td></td><td>文本模式（AT+CMGF=1）下，表示&lt;data&gt;(或&lt;cdata&gt;)的字符长度；PDU模式（AT+CMGF=0）下，表示八位字节格式的实际TP数据单元长度（即RP层的短消息服务中心地址中的八位字节将不计算在该长度内）。</td></tr><tr><td>&lt;mr&gt;</td><td>整型。消息参考值。详情参考3GPP TS 23.040 TP-Message-Reference。</td></tr><tr><td>&lt;err&gt;</td><td>错误码。参考第12.6章。</td></tr></table>

# 举例

<table><tr><td>AT+CMGF=1</td><td>//设置短消息模式为文本模式</td></tr><tr><td>OK</td><td></td></tr><tr><td>AT+CSCS=&quot;GSM&quot;</td><td>//设置 TE 输入字符集格式为 GSM 格式</td></tr><tr><td>OK</td><td></td></tr><tr><td>AT+CMGS=&quot;15021012496&quot;</td><td></td></tr><tr><td>&gt; &lt;This is a test from Quectel&gt;</td><td>//输入短消息内容，Ctrl+Z 发送，ESC 取消发送</td></tr><tr><td>+CMGS: 247</td><td></td></tr><tr><td>OK</td><td></td></tr></table>

# 9.9. AT+CMMS 发送多条短消息

该命令用于控制短消息中断协议链路的连续性。若启用该功能（且当前使用的网络支持），链路保持打开，此情况下可快速发送多条短消息。

<table><tr><td colspan="2">AT+CMMS 发送多条短消息</td></tr><tr><td rowspan="2">测试命令
AT+CMMS=?</td><td>响应
+CMMS: (支持的&lt;n&gt;列表)</td></tr><tr><td>OK</td></tr><tr><td rowspan="2">查询命令
AT+CMMS?</td><td>响应
+CMMS: &lt;n&gt;</td></tr><tr><td>OK</td></tr><tr><td>设置命令
AT+CMMS=&lt;n&gt;</td><td>响应
OK
或者
ERROR
若错误与ME功能相关:
+CMS ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>120秒,取决于网络状态</td></tr><tr><td>特性说明</td><td>该命令立即生效。</td></tr><tr><td>参考
3GPP TS 27.005</td><td></td></tr></table>

# 参数

<table><tr><td colspan="2">整型。是否启用短消息中断协议链路功能。</td></tr><tr><td>0</td><td>禁用此功能</td></tr><tr><td>1</td><td>保持该功能启用状态直至要发送的最新命令（AT+CMGS、AT+CMSS等）的响应与下一条要发送的命令之间的时间间隔超过1~5秒（具体值取决于ME）。随后ME关闭链路，TA自动切换&lt;n&gt;为0</td></tr><tr><td>2</td><td>启用该功能。若要发送的最新命令的响应与下一条要发送的命令之间的时间间隔超过1~5秒（具体值取决于ME），ME关闭链路，但TA不会自动切换&lt;n&gt;为0</td></tr><tr><td colspan="2">错误码。参考第12.6章。</td></tr></table>

# 备注

执行查询命令后，请等待 5~10 秒后再执行设置命令，否则，可能会返回错误码+CMS ERROR: 500。

# 9.10. AT+CMGW 存储短消息

该命令用于写入一条短消息（SMS-DELIVER 或 SMS-SUBMIT）并存储至<mem2>，并返回已存储短消息的存储位置<index>。通过<stat>，可将短消息设置为指定的状态。默认情况下短消息状态设置为"STO UNSENT"。输入数据语句同 AT+CMGS 的设置命令相同。

<table><tr><td colspan="2">AT+CMGW 存储短消息</td></tr><tr><td>测试命令</td><td>响应</td></tr><tr><td>AT+CMGW=?</td><td>OK</td></tr><tr><td>设置命令</td><td>响应</td></tr><tr><td>1)文本模式(AT+CMGF=1):</td><td>若消息写入成功:</td></tr><tr><td>AT+CMGW=&lt;oa/da&gt;[,&lt;tooa/toda&gt;[,&lt;stat&gt;]]&lt;CR&gt;</td><td>+CMGW:&lt;index&gt;</td></tr><tr><td>&gt;输入文本</td><td>OK</td></tr><tr><td>Ctrl+Z发送/ESC取消发送</td><td></td></tr><tr><td>2)PDU模式(AT+CMGF=0):</td><td>若错误与ME功能相关:</td></tr><tr><td>AT+CMGW=&lt;length&gt;[,&lt;stat]&gt;&lt;CR&gt;</td><td>+CMS ERROR:&lt;err&gt;</td></tr><tr><td>指定PDU</td><td></td></tr><tr><td>Ctrl+Z发送/ESC取消发送</td><td></td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>-</td></tr><tr><td>参考</td><td></td></tr><tr><td>3GPP TS 27.005</td><td></td></tr></table>

# 参数

<table><tr><td>&lt;da&gt;</td><td>字符串类型。目标地址。详情参考3GPP TS 23.040 TP-Destination-Address Address-Value字段；BCD码（或GSM7位默认字母格式的字符）转换为当前选择的TE字符集中的字符（详情参考3GPP TS 27.007中的AT+CSCS）。地址类型由&lt;toda&gt;指定。</td></tr><tr><td>&lt;oa&gt;</td><td>字符串类型。发送方地址。详情参考3GPP TS 23.040 TP-Originating-Address Address-Value字段；BCD码（或GSM7位默认字母格式的字符）转换为当前选择的TE字符集中的字符（详情参考3GPP TS 27.007中的AT+CSCS）。地址类型由&lt;tooa&gt;指定。</td></tr><tr><td>&lt;tooa&gt;</td><td>整型。发送方地址类型。详情参考3GPP TS 24.011 TP-Originating-Address Type-of-Address（默认值参考&lt;toda&gt;）。</td></tr><tr><td>&lt;stat&gt;</td><td>1）文本模式，字符串类型。</td></tr><tr><td></td><td>"REC UNREAD"已接收但未读的短消息</td></tr><tr><td></td><td>"REC READ"已接收且已读的短消息</td></tr><tr><td></td><td>"STO UNSENT"已存储但未发送的短消息</td></tr><tr><td></td><td>"STO SENT"已存储且已发送的短消息</td></tr><tr><td></td><td>"All"所有短消息</td></tr><tr><td></td><td>2）PDU模式，整型。</td></tr><tr><td></td><td>0 已接收但未读的短消息</td></tr><tr><td></td><td>1 已接收且已读的短消息</td></tr><tr><td></td><td>2 已存储但未发送的短消息</td></tr><tr><td></td><td>3 已存储且已发送的短消息</td></tr><tr><td></td><td>4 所有短消息</td></tr><tr><td>&lt;tod&gt;</td><td>整型。接收方地址类型。详情参考 3GPP TS 24.011 TP-Recipient-Address Type-of-Address字段。</td></tr><tr><td>&lt;length&gt;</td><td>整型。短消息长度。</td></tr><tr><td></td><td>文本模式（AT+CMGF=1）下，表示&lt;data&gt;(或&lt;cdata&gt;)消息体的字符长度；PDU模式（AT+CMGF=0）下，表示八位实际TP数据单元的长度（即RP层的SMSC地址中的八位字符将不计算在该长度内）。</td></tr><tr><td>&lt;沪深&gt;</td><td>短消息情况下：3GPP TS 24.011服务中心地址，遵循3GPP TS 23.040TPDU，十六进制格式；ME/TA将TP数据单元中每八位字符转换为包含2个IRA字符的十六进制数字（如：整数取值为42的八位字符作为2位数字（2A，即IRA50和65）发送给TE）。</td></tr><tr><td>&lt;index&gt;</td><td>整型。存储器&lt;mem2&gt;的短消息序号。</td></tr><tr><td>&lt;mem2&gt;</td><td>字符串类型。用于写入和发送短消息的存储器。"SM"(U)SIM卡"ME"移动设备</td></tr><tr><td>&lt;err&gt;</td><td>错误码。参考第12.6章。</td></tr></table>


举例


```txt
AT+CMGF=1 //设置短消息模式为文本模式。  
OK  
AT+CSCS="GSM" //设置TE输入字符集格式为GSM格式。  
OK  
AT+CMGW="15021012496"  
> <This is a test from Quectel> //输入短消息文本内容，按Ctrl+Z写入短消息，按ESC取消发送。  
+CMGW:4  
OK  
AT+CMGF=0 //设置短消息模式为PDU模式。  
OK  
AT+CMGW=18  
> 0051FF00000008000A0500030002016D4B8BD5  
+CMGW:5  
OK
```

# 9.11. AT+CMSS 从存储器发送短消息

该命令用 于 从 存 储器<mem2>中发 送 指 定<index>的短 消 息 （SMS-SUBMIT）。 若指定了SMS-SUBMIT 短消息接收方地址<da>，则在发送短消息时使用新地址替换存储器中短消息包含的目的地址。发送成功后，参考值<mr>将返回给TE。非请求发送状态报告结果码的参数值可进行短消息识别。


AT+CMSS 从存储器发送短消息


<table><tr><td>测试命令
AT+CMSS=?</td><td>响应
OK</td></tr><tr><td rowspan="5">设置命令
AT+CMSS=&lt;index&gt;[,&lt;da&gt;[,&lt;todao&gt;]</td><td>响应
1) 文本模式 (AT+CMGF=1) 且执行成功:
+CMSS: &lt;mr&gt;[,&lt;scts&gt;]</td></tr><tr><td>OK</td></tr><tr><td>2) PDU 模式 (AT+CMGF=0) 且执行成功:
+CMSS: &lt;mr&gt;[,&lt;ackpdu&gt;]</td></tr><tr><td>OK
或者
ERROR</td></tr><tr><td>若错误与 ME 功能相关:
+CMS ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>120秒, 由网络状态决定</td></tr><tr><td>特性说明</td><td>-</td></tr><tr><td>参考
3GPP TS 27.005</td><td></td></tr></table>

# 参数

<table><tr><td colspan="2">整型。存储器位置编号。</td></tr><tr><td colspan="2">字符串类型。目标地址。详情参考3GPP TS 23.040 TP-Destination-Address Address-Value字段；BCD码（或GSM 7位默认字母格式的字符）转换为当前选择的TE字符集中的字符（详情参考3GPP TS 27.007中的AT+CSCS）；地址类型由&lt;toda&gt;指定。</td></tr><tr><td colspan="2">整型。接收方地址类型。详情参考3GPP TS 24.011 TP-Destination-AddressType-of-Address。</td></tr><tr><td colspan="2">整型。短消息参考。详情参考3GPP TS 23.040 TP-Message-Reference。</td></tr><tr><td colspan="2">字符串类型。服务中心时间戳。详情参考3GPP TS 23.040 TP-Service-Centre-Time-Stamp。（参考&lt;dt&gt;）</td></tr><tr><td colspan="2">字符串类型。格式与短消息中的&lt;沪深&gt;的格式相同，但无3GPP TS 24.011 SC中的地址字</td></tr></table>

```txt
段。  
<mem2> 字符串类型。用于写入和发送短消息的存储器。"SM"(U)SIM卡"ME"移动设备  
<err> 错误码。参考第12.6章。
```

# 举例

```txt
AT+CMGF=1 //设置短消息模式为文本模式。  
OK  
AT+CSCS="GSM" //设置TE输入字符集格式为GSM格式。  
OK  
AT+CMGW="15021012496"  
>Hello //输入短消息内容，Ctrl+Z发送短消息，ESC取消发送。  
+CMGW:4  
OK  
AT+CMSS=4 //从存储器中发送<index>为4的短消息。  
+CMSS:54  
OK
```

# 9.12. AT+CNMA 新短消息确认

该命令用于确认直接发送至 TE 的新消息（SMS-DELIVER 或 SMS-STATUS-REPORT）是否已经成功发送。若 UE未在需求时间（网络超时）内收到确认，会发送 RP-ERROR 至网络。UE可通过设置AT+CNMI的参数<mt>和<ds>为0自动禁止发送至 TE。

<table><tr><td colspan="2">AT+CNMA 新短消息确认</td></tr><tr><td>测试命令
AT+CNMA=?</td><td>响应
+CNMA: (支持的&lt;n&gt;列表)</td></tr><tr><td></td><td>OK</td></tr><tr><td>执行命令
AT+CNMA</td><td>响应
OK
或者
ERROR</td></tr><tr><td></td><td>若错误与ME功能相关:
+CMS ERROR: &lt;err&gt;</td></tr><tr><td>设置命令</td><td>响应</td></tr><tr><td>AT+CNMA=&lt;n&gt;</td><td>OK
或者
ERROR

若错误与ME功能相关:
+CMS ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>-</td></tr><tr><td>参考
3GPP TS 27.005</td><td></td></tr></table>

# 参数

```txt
整型。PDU模式所需参数。命令操作类似文本模式发送肯定应答（RP-ACK）至网络，仅PDU模式下接受发送否定应答（RP-ERROR）至网络，仅PDU模式下接受错误码。参考第12.6章。
```

# 备注

仅当 AT+CSMS 中<service>为 1（phase $^ { 2 + }$ ）且模块下发了如下对应 URC 时，方可使用该执行命令和设置命令：

+CMT: <mt> $^ { \circ 2 }$ ，新消息类别为 0、1、3 和无

+CMT: <mt> $^ { - 3 }$ ，新消息类别为 0和3

+CDS: <ds>=1 

# 举例

```csv
AT+CSMS=1  
+CSMS: 1,1,1  
OK  
AT+CNMI=1,2,0,0,0  
OK  
+CMT: "+"8615021012496", "18/12/15,17:07:21+32", 145,4,0,0,"+8613800551500", 145,28  
This is a test from Quectel. //收到新短消息，直接输出短消息内容。  
AT+CNMA //向网络发送确认消息。  
OK  
AT+CNMA  
+CMS ERROR: 340 //第二次返回错误，仅需确认一次。
```

# 9.13. AT+CNMI 设置短消息上报方式

该命令用于配置模块收到新短消息时的上报方式。该设置命令选择在 TE 处于活动状态时（DTR 处于低电平（ON）），从网络接收到的新消息指示给 TE 的方式。如果 TE 处于非活动状态（DTR 处于高电平（OFF）），则应按照3GPP TS 23.038 中的规定进行消息接收。

<table><tr><td colspan="2">AT+CNMI 设置短消息上报方式</td></tr><tr><td rowspan="2">测试命令
AT+CNMI=?</td><td>响应
+CNMI: (支持的&lt;mode&gt;列表), (支持的&lt;mt&gt;列表), (支持的&lt;bm&gt;列表), (支持的&lt;ds&gt;列表), (支持的&lt;bfr&gt;列表)</td></tr><tr><td>OK</td></tr><tr><td rowspan="2">查询命令
AT+CNMI?</td><td>响应
+CNMI: &lt;mode&gt;,&lt;mt&gt;,&lt;bm&gt;,&lt;ds&gt;,&lt;bfr&gt;</td></tr><tr><td>OK</td></tr><tr><td rowspan="2">设置命令
AT+CNMI[=&lt;mode&gt;[,&lt;mt&gt;[,&lt;bm&gt;[,&lt;ds&gt;[,&lt;bfr&gt;&gt;]]]]]</td><td>响应
OK
或者
ERROR</td></tr><tr><td>若错误与ME功能相关:
+CMS ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>-</td></tr><tr><td>参考
3GPP TS 27.005</td><td></td></tr></table>

# 参数

<table><tr><td>&lt;mode&gt;</td><td>整型。</td></tr><tr><td></td><td>0 缓冲TA中的非请求结果码。若TA结果码缓冲区已满，结果码指示可以存储在其他缓冲区或者丢弃最早的结果码指示，替换为新接收到的指示</td></tr><tr><td></td><td>1 若TA-TE间的链路被保留（即处于在线数据模式），丢弃指示并拒绝新接收的短消息结果码指示，否则，直接转发给TE</td></tr><tr><td></td><td>2 若TA-TE间的链路被保留（比如：处于在线数据模式），缓冲TA中的非请求结果码并将结果码发送给TE，否则，直接转发给TE</td></tr><tr><td>&lt;mt&gt;</td><td>整型。新短消息上报方式。存储接收到的短消息规则取决于其数据编码方案（参考3GPP TS 23.038）和首选存储器（AT+CPMS）的设置，其值为：</td></tr><tr><td></td><td>0 不将SMS-DELIVER指示发送给TE</td></tr><tr><td></td><td>1 若SMS-DELIVER存储至ME/TA，新短消息提示通过URC+CMTI:&lt;mem&gt;,&lt;index&gt;</td></tr><tr><td></td><td>方式发送给 TE</td></tr><tr><td>2</td><td>新短消息SMS-DELIVER（第2类除外）通过URC+CMT: [&lt;alpha&gt;],&lt;length&gt;&lt;CR&gt;</td></tr><tr><td></td><td>&lt;LF&gt;&lt;pdu&gt;(PDU模式)或者+CMT: &lt;oa&gt;[,&lt;alpha&gt;,&lt;scts&gt;[,&lt;tooa&gt;,&lt;fo&gt;,&lt;pid&gt;,&lt;dcs&gt;,&lt;sca&gt;,&lt;tosca&gt;,&lt;length&gt;]&lt;CR&gt;&lt;LF&gt;&lt;data&gt;(文本模式),相关参数解释见AT+CSDH命令)或^HCMT: &lt;oa&gt;,&lt;scts&gt;,&lt;lang&gt;,&lt;fmt&gt;,&lt;length&gt;,&lt;prt&gt;,&lt;priv&gt;,&lt;type&gt;,&lt;stat&gt;&lt;CR&gt;&lt;LF&gt;&lt;data&gt;(CDMA短消息文本模式)方式发送给TE。第2类消息结果指示如&lt;mt&gt;=1所定义</td></tr><tr><td>3</td><td>在收到第3类短消息SMS-DELIVER时,新短消息通过&lt;mt&gt;=2时定义的URC发送给TE。非第3类短消息,新短消息通过&lt;mt&gt;=1时定义的URC发送给TE</td></tr><tr><td>整型。存储接收的CBM规则取决于其数据编码方案(详情参考3GPP TS 23.038)和选择小区广播消息类型(AT+CSCB)的设置。</td><td></td></tr><tr><td>0</td><td>无CBM指示发送到TE</td></tr><tr><td>2</td><td>收到的CBM使用如下URC直接发送到TE:</td></tr><tr><td></td><td>+CBM:&lt;length&gt;&lt;CR&gt;&lt;LF&gt;&lt;pdu&gt;(PDU模式)或</td></tr><tr><td></td><td>+CBM:&lt;sn&gt;,&lt;mid&gt;,&lt;dcs&gt;,&lt;page&gt;,&lt;pages&gt;&lt;CR&gt;&lt;LF&gt;&lt;data&gt;(文本模式)</td></tr><tr><td>整型。短消息状态报告的上报方式。</td><td></td></tr><tr><td>0</td><td>不将状态报告SMS-STATUS-REPORT发送给TE</td></tr><tr><td>1</td><td>状态报告SMS-STATUS-REPORT通过如下URC上报TE:</td></tr><tr><td></td><td>+CDS:&lt;length&gt;&lt;CR&gt;&lt;LF&gt;&lt;pdu&gt;(PDU模式)或者</td></tr><tr><td></td><td>+CDS:&lt;fo&gt;,&lt;mr&gt;,[&lt;ra&gt;,[&lt;tora&gt;,&lt;scts&gt;,&lt;dt&gt;,&lt;st&gt;(文本模式)</td></tr><tr><td>2</td><td>若SMS-STATUS-REPORT被存储在ME/TA,消息状态通过如下URC上报TE:</td></tr><tr><td></td><td>+CDSI:&lt;mem&gt;,&lt;index&gt;</td></tr><tr><td>整型。</td><td></td></tr><tr><td>0</td><td>当&lt;mode&gt;为1或2时,将TA缓冲区的非请求结果码发送至TE(发送错误码前将返回OK)</td></tr><tr><td>1</td><td>当&lt;mode&gt;为1或2时,清空TA缓冲区的非请求结果码</td></tr><tr><td colspan="2">错误码。参考第12.6章。</td></tr></table>

# 备注

URC 说明：

+CMTI: <mem>,<index> 

表示接收到新消息

+CMT: [<alpha>],<length><CR><LF><pdu> 

表示直接输出短消息

+CBM: <length><CR><LF><pdu> 

表示直接输出小区广播消息

# 举例

AT+CMGF=1 

//设置短消息模式为文本模式。

OK 

AT+CSCS="GSM" 

//设置TE 输入字符集格式为 GSM格式。

OK 

```javascript
AT+CNMI=1,2,0,1,0 //设置SMS-DELIVER消息直接发送至TE。 OK +CMT: "+8615021012496","18/12/15,17:07:21+32",145,4,0,0,"+8613800551500",145,28 This is a test from Quectel. //收到新短消息，直接输出短消息内容。
```

# 9.14. AT+CSCB 选择小区广播消息类型

该命令用于选择ME接收到的CBM类型。

<table><tr><td colspan="2">AT+CSCB 选择小区广播消息类型</td></tr><tr><td>测试命令
AT+CSCB=?</td><td>响应
+CSCB: (支持的&lt;mode&gt;列表)
OK</td></tr><tr><td>查询命令
AT+CSCB?</td><td>响应
+CSCB: &lt;mode&gt;,&lt;mids&gt;,&lt;dcss&gt;
OK</td></tr><tr><td>设置命令
AT+CSCB=&lt;mode&gt;,&lt;mids&gt;[,&lt;dcss&gt;]</td><td>响应
OK
若错误与ME功能相关:
+CMS ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>该命令立即生效;
参数配置自动保存。</td></tr><tr><td>参考
3GPP TS 27.005</td><td></td></tr></table>

# 参数

```txt
整型。表示是否接收由<mids>和<dcss>指定的消息类型。0接收1不接收字符串类型。所有可能的CBM消息标识的组合（参见<mid>）。如"0,1,5,320-478,922"。字符串类型。所有可能的数据编码方案的组合。如"0-3,5"(参见<dcs>)。默认值为空字符串。错误码。参考第12.6章。
```

# 9.15. AT+CSDH 设置文本模式下参数显示

该命令用于控制是否在文本模式下的结果码中显示详细的报头信息。

<table><tr><td colspan="2">AT+CSDH 设置文本模式下参数显示</td></tr><tr><td rowspan="2">测试命令
AT+CSDH=?</td><td>响应
+CSDH: (支持的&lt;show&gt;列表)</td></tr><tr><td>OK</td></tr><tr><td rowspan="2">查询命令
AT+CSDH?</td><td>响应
+CSDH: &lt;show&gt;</td></tr><tr><td>OK</td></tr><tr><td>设置命令
AT+CSDH=&lt;show&gt;</td><td>响应
OK
或者
ERROR</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>该命令立即生效;
参数配置不保存。</td></tr><tr><td>参考
3GPP TS 27.005</td><td></td></tr></table>

# 参数

<table><tr><td>&lt;show&gt;</td><td>整型。</td></tr><tr><td></td><td>0 在结果码中不显示下述头信息:对于文本模式下的SMS-DELIVER和SMS-SUBMIT类型短消息,+CSCA和+CSMP的结果码不包含&lt;sca&gt;、&lt;tosca&gt;、&lt;fo&gt;、&lt;vp&gt;、&lt;pid&gt;和&lt;dcs&gt;; +CMT、+CMGL和+CMGR的结果码中不包含&lt;length&gt;、&lt;tod&gt;或&lt;tooa&gt;</td></tr><tr><td></td><td>1 在结果码中显示头信息</td></tr></table>

# 举例

```txt
AT+CSDH=0  
OK  
AT+CMGR=2  
+CMGR: "STO UNSENT", "", <This is a test from Quectel> OK  
AT+CSDH=1 
```

```txt
OK   
AT+CMGR=2   
+CMGR:"STO UNSENT","",128,17,0,0,143,"+8613800551500",145,18   
<This is a test from Quectel>   
OK 
```

# 9.16. AT+CSMP 设置短消息文本模式参数

在文本模式下（AT+CMGF=1），当向网络侧发送短消息或将短消息存放在存储器中时，该命令用于设置需要附加的参数取值。除此之外，还可以用于设置从SMSC接收到该短消息时算起的有效期（<vp>的取值范围：0~255）或定义有效期终止的绝对时间（<vp>为字符串时）。

<table><tr><td colspan="2">AT+CSMP 设置短消息文本模式参数</td></tr><tr><td>测试命令</td><td>响应</td></tr><tr><td>AT+CSMP=?</td><td>OK</td></tr><tr><td>查询命令</td><td>响应</td></tr><tr><td>AT+CSMP?</td><td>+CSMP: &lt;fo&gt;,&lt;vp&gt;,&lt;pid&gt;,&lt;dcs&gt;OK</td></tr><tr><td>设置命令</td><td>响应</td></tr><tr><td>AT+CSMP=&lt;fo&gt;[,&lt;vp&gt;[,&lt;pid&gt;[,&lt;dcs&gt;] ]]</td><td>OK或者ERROR若错误与ME功能相关: +CMS ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>该命令立即生效; 参数配置不保存。</td></tr><tr><td>参考</td><td></td></tr><tr><td>3GPP TS 27.005</td><td></td></tr></table>

# 参数

```txt
整型。第一个八位字节。由命令或结果码决定。详情参考3GPP TS23.040SMS-DELIVER、SMS-SUBMIT（默认为17）、SMS-STATUS-REPORT或SMS-COMMAND的第一个八位字节。只要输入过一个有效参数值，则该参数后续可省略。<vp> 整型或者字符串类型。有效期。取决于SMS-SUBMIT的<fo>的设置，详细参考3GPP TS23.040TP-Validity-Period（参考dt）。默认值：167。<pid> 整型。协议标识符。详情参考3GPP TS23.040TP-Protocol-Identifier。默认值：0。
```

<table><tr><td>&lt;dcs&gt;</td><td>整型。数据编码方案。取决于该命令或结果码：3GPP TS 23.038 SMS 数据编码方案（默认值：0）或小区广播数据编码方案。</td></tr><tr><td>&lt;err&gt;</td><td>错误码。参考第12.6章。</td></tr></table>

# 9.17. AT+QCMGS 发送级联短消息

该命令用于发送级联短消息。与 AT+CMGS 不同，通过该命令发送一个级联短消息时，每段级联短消息都必须由附加参数（<uid>、<msg_seg>和<msg_total>）标识。分段发送所有短消息时，必须多次（由<msg_total>设置）执行该命令。该命令仅用于文本模式下（AT+CMGF=1）。

<table><tr><td colspan="2">AT+QCMGS 发送级联短消息</td></tr><tr><td>测试命令</td><td>响应</td></tr><tr><td>AT+QCMGS=?</td><td>OK</td></tr><tr><td>设置命令</td><td>响应</td></tr><tr><td>文本模式（AT+CMGF=1）:</td><td>若处于文本模式下（AT+CMGF=1）且命令执行成功:</td></tr><tr><td>AT+QCMGS=&lt;da&gt;[,&lt;tod&gt;a][,&lt;uid&gt;,&lt;msg_seg&gt;,&lt;msg_total]&gt;&lt;CR&gt;</td><td>+QCMGS: &lt;mr&gt;</td></tr><tr><td>&gt;输入文本</td><td>OK</td></tr><tr><td>Ctrl+Z发送/ESC取消发送</td><td>或者</td></tr><tr><td></td><td>ERROR</td></tr><tr><td></td><td>若错误与ME功能相关:</td></tr><tr><td></td><td>+CMS ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>120秒，由网络决定。</td></tr><tr><td>特性说明</td><td>该命令立即生效;</td></tr><tr><td></td><td>参数配置不保存。</td></tr></table>

# 参数

<table><tr><td>&lt;uid&gt;</td><td>整型。用户数据标头（UDH）中的消息标识。范围：0~255。该参数由用户定义和输入。同一条级联消息的所有分段必须使用相同的&lt;uid&gt;。不同的级联消息应使用不同的&lt;uid&gt;。</td></tr><tr><td rowspan="2">&lt;msg_seg&gt;</td><td>整型。级联消息序号。范围：0~7。</td></tr><tr><td>&lt;msg_seg&gt;=0：忽略该值并将其视为非级联消息。</td></tr><tr><td rowspan="2">&lt;msg_total&gt;</td><td>整型。一条级联消息的分段总数量。范围：0~7。</td></tr><tr><td>&lt;msg_seg&gt;=0或1：忽略该值并将其视为非级联消息。</td></tr><tr><td>&lt;da&gt;</td><td>参见AT+CMGS。</td></tr><tr><td>&lt;toda&gt;</td><td>参见AT+CMGS。</td></tr><tr><td>&lt;mr&gt;</td><td>参见AT+CMGS。</td></tr><tr><td>&lt;err&gt;</td><td>错误码。参考第12.6章。</td></tr></table>

# 备注

1. 对于级联短消息来说，最大长度将被减少至用户数据报(UDH)的长度。3GPP TS 23.040 定义了两种UDH 长度：6字节和7字节。因此，两种<uid>为8 位（6 字节）和16 位（7 字节）。AT+QCMGS使用 8 位<uid>。

GSM 7位默认字母数据编码方案情况下，每个分段级联消息的最大长度为（140个八位字节 -6）$\times 8 / 7 = 1 5 3$ 个字符。

⚫ 16 位UCS2数据编码方案情况下，每个分段级联消息的最大长度为 $\left( 1 4 0 - 6 \right) / 2 = 6 7$ 个字符。

⚫ 8 位数据编码方案情况下，每个分段级联消息的最大长度为 $1 4 0 - 6 = 1 3 4$ 个字符。

2. <mr> 整型，位于 Message-Reference 字段，MS发送给SC的SMS-SUBMIT 或SMS-COMMAND的参考号，用于确认是否已从 SC 副本接收到 SMS-DELIVER。

<uid> UDH 字段，级联短消息标识。与<mr>不同，每个分段的级联短消息拥有同一个<uid>，但是<mr>必须递增。

3. AT+QCMGS 不支持以 PDU 模式(AT+CMGF=0)发送消息。

# 举例

```txt
AT+CMGF=1 //设置SMS模式为文本模式。  
OK  
AT+CSCS="GSM" //将字符集设置为TE使用的GSM。  
OK  
AT+QCMGS="15056913384",120,1,2 //设置<uid>为120，并发送第一段级联SMS。  
>ABCD //输入文本。Ctrl+Z发送，ESC取消发送。  
+QCMGS:190  
OK  
AT+QCMGS="15056913384",120,2,2 //发送第二段级联SMS。  
>EFGH //输入文本。Ctrl+Z发送，ESC取消发送。  
+QCMGS:191  
OK
```

# 9.18. AT+QCMGR 读取级联短消息

该命令的功能与 $\mathsf { A T } { + } \mathsf { C M G R }$ 相似，但该命令读取的是一个分段级联消息。命令执行完成后，将额外返回参数：<uid>、<msg_seg>和<msg_total>。根据这三个参数，可以将几个分段消息级联到同一条消息中。该命令仅用于文本模式。（AT+CMGF=1）

<table><tr><td colspan="2">AT+QCMGR 读取级联短消息</td></tr><tr><td>测试命令</td><td>响应</td></tr><tr><td>AT+QCMGR=?</td><td>OK</td></tr><tr><td>设置命令</td><td>响应</td></tr><tr><td>AT+QCMGR=&lt;index&gt;</td><td>若处于文本模式下（AT+CMGF=1）且命令执行成功：</td></tr><tr><td></td><td>对于SMS-DELIVER: +QCMGR: &lt;stat&gt;,&lt;oa&gt;,[&lt;alpha&gt;,[&lt;scts&gt;,[&lt;tooa&gt;,&lt;pi d&gt;,&lt;dcs&gt;,&lt;sca&gt;,&lt;length&gt;][,&lt;uid&gt;,&lt;msg_seg&gt;,&lt;msg_total&gt;]&lt;CR&gt;&lt;LF&gt;&lt;data&gt;</td></tr><tr><td></td><td>OK</td></tr><tr><td></td><td>对于SMS-SUBMIT: +QCMGR: &lt;stat&gt;,&lt;da&gt;,[&lt;alpha&gt;,[&lt;toda&gt;,&lt;fo&gt;,&lt;pid&gt;,&lt;dcs&gt;,[&lt;vp&gt;,&lt;sca&gt;,&lt;length&gt;][,&lt;uid&gt;,&lt;msg_seg&gt;,&lt;msg_total&gt;]&lt;CR&gt;&lt;LF&gt;&lt;data&gt;</td></tr><tr><td></td><td>OK</td></tr><tr><td></td><td>对于SMS-STATUS-REPORT: +QCMGR: &lt;stat&gt;,&lt;fo&gt;,&lt;mr&gt;,[&lt;ra&gt;,[&lt;tora&gt;,&lt;scts&gt;,&lt;dt&gt;,&lt;st&gt;</td></tr><tr><td></td><td>OK</td></tr><tr><td></td><td>对于SMS-COMMAND: +QCMGR: &lt;stat&gt;,&lt;fo&gt;,&lt;ct&gt;,[&lt;pid&gt;,[&lt;mn&gt;,[&lt;tda&gt;,[&lt;tod a]],&lt;length&gt;&lt;CR&gt;&lt;LF&gt;&lt;cdata&gt;]</td></tr><tr><td></td><td>OK</td></tr><tr><td></td><td>若错误与ME功能相关: +CMS ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>取决于消息内容长度</td></tr><tr><td>特性说明</td><td>该命令立即生效； 参数配置自动保存。</td></tr></table>


参数


<table><tr><td>&lt;uid&gt;</td><td>整型。用户数据报头（UDH）中的消息标识。范围：0~255。同一条级联消息的所有分段必须使用相同的&lt;uid&gt;。不同的级联消息应使用不同的&lt;uid&gt;。</td></tr><tr><td>&lt;msg_seg&gt;</td><td>整型。级联消息序号。范围：1~7。</td></tr><tr><td>&lt;msg_total&gt;</td><td>整型。一条级联消息的分段数量。范围：2~7。其他参数详情，参见AT+CMGR。</td></tr><tr><td>&lt;err&gt;</td><td>错误码。参考第12.6章。</td></tr></table>

# 备注

1. AT+QCMGR 的<uid>与 AT+QCMGS 中的<uid>不同。UE 可能会收到 8 位或 16 位<uid>的级联消息。因此，它的最大值有两种情况：8 位为 255，而 16位为 65535。

2. 若读取的消息不是级联消息，响应结果中将不显示<uid>、<msg_seg>和<msg_total>。

# 举例

```csv
+CMTI:"SM",3 //收到第一条分段级联消息。  
+CMTI:"SM",4 //收到第二条分段级联消息。  
AT+QCMGR=3 //读取第一条分段级联消息。  
+QCMGR:"REC UNREAD","+8615056913384","18/12/20,14:44:37+32",120,1,2ABCD  
OK  
AT+QCMGR=4 //读取第二条分段级联消息。  
+QCMGR:"REC UNREAD","+8615056913384","18/12/20,14:44:37+32",120,2,2EFGH  
OK
```

# 10 分组域命令

# 10.1. AT+CGATT PS 域附着或去附着

该设置命令用于将 MT 附着于 PS 域，或者将 MT 从 PS 域分离。命令完成后，MT 保持在 V.250 命令状态。如果 MT 已经处于请求状态，则将忽略该命令，并且仍响应 OK。如果MT无法实现请求状态，将响应 ERROR 或+CME ERROR。

<table><tr><td colspan="2">AT+CGATT PS域附着或去附着</td></tr><tr><td rowspan="2">测试命令
AT+CGATT=?</td><td>响应
+CGATT: (支持的 state&gt;列表)</td></tr><tr><td>OK</td></tr><tr><td rowspan="2">查询命令
AT+CGATT?</td><td>响应
+CGATT: &lt;state&gt;</td></tr><tr><td>OK</td></tr><tr><td rowspan="2">设置命令
AT+CGATT=&lt;state&gt;</td><td>响应
OK
或者
ERROR</td></tr><tr><td>若错误与MT功能相关:
+CME ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>140秒,取决于网络状态</td></tr><tr><td>特性说明</td><td>该命令立即生效;
参数配置不保存。</td></tr><tr><td>参考
3GPP TS 27.007</td><td></td></tr></table>

# 参数

<state> 

整型。PS 附着状态。

0 分离状态

1 附着状态

<table><tr><td colspan="2">设其他值为保留值，设置后将返回 ERROR。</td></tr><tr><td>&lt;err&gt;</td><td>错误码。参考第12.5章。</td></tr></table>

# 举例

```txt
AT+CGATT=1 //附着到PS域。  
OK  
AT+CGATT=0 //从PS域分离。  
OK  
AT+CGATT? //查询当前PS域状态。  
+CGATT:0  
OK
```

# 10.2. AT+CGDCONT 定义 PDP 上下文

该命令为上下文标识<cid>指定PDP上下文参数。设置命令的一种特殊形式AT+CGDCONT=<cid>表示删除<cid>对应的 PDP 上下文参数，使其变成未定义。不允许更改已激活上下文的定义。该查询命令返回每个已定义PDP上下文的当前配置。

<table><tr><td colspan="2">AT+CGDCONT 定义 PDP 上下文</td></tr><tr><td>测试命令
AT+CGDCONT=?</td><td>响应
+CGDCONT: (支持的&lt;cid&gt;列表),&lt;PDP_type&gt;,&lt;APN&gt;,&lt;P
P_addr&gt;,(支持的&lt;data_comp&gt;列表),(支持的&lt;head_com
p&gt;列表),(支持的&lt;Pv4AddrAlloc&gt;列表),(支持的&lt;request_type&gt;列表),(支持的&lt;P-CSCF_discovery&gt;列表),(支持的&lt;IM_
CN_Signalling_Flag_Ind&gt;列表)
OK</td></tr><tr><td>查询命令
AT+CGDCONT?</td><td>响应
+CGDCONT: &lt;cid&gt;,&lt;PDP_type&gt;,&lt;APN&gt;,&lt;PDP_addr&gt;,&lt;d
ata_comp&gt;,&lt;head_comp&gt;[...]
OK</td></tr><tr><td>设置命令
AT+CGDCONT=&lt;cid&gt;[,&lt;PDP_type&gt;[,&lt;APN&gt;[,&lt;PDP_addr&gt;[,&lt;data_comp&gt;[,&lt;h
ead_comp&gt;[,&lt;Pv4AddrAlloc&gt;[,&lt;request
type&gt;[,&lt;P-CSCF_discovery&gt;[,&lt;IM_C
N_Signalling_Flag_Ind]]]]]]]]</td><td>响应
OK
或者
ERROR</td></tr><tr><td>最大响应时间</td><td>3秒</td></tr><tr><td>特性说明</td><td>该命令立即生效；
参数配置自动保存。</td></tr><tr><td>参考
3GPP TS 27.007</td><td></td></tr></table>

# 参数

<table><tr><td colspan="2">整型。PDP上下文标识，用于指定特定PDP上下文的定义。范围：1~15。该参数是TE-MT接口的本地参数，在其他与PDP上下文相关的命令中使用。允许值的范围由测试命令返回（最小值为1）。</td></tr><tr><td colspan="2">字符串类型。指定分组数据协议类型。</td></tr><tr><td>&quot;IP&quot;</td><td>互联网协议版本4（IETF STD 5）</td></tr><tr><td>&quot;PPP&quot;</td><td>点对点协议（IETF STD 51）</td></tr><tr><td>&quot;IPV6&quot;</td><td>互联网协议版本6</td></tr><tr><td>&quot;IPV4V6&quot;</td><td>引入虚拟&lt;PDP_type&gt;处理双IP堆栈UE功能</td></tr><tr><td colspan="2">字符串类型。接入点名称，用于选择GGSN或外部分组数据网络的逻辑名称。若该值为空或省略时，将使用订阅值。</td></tr><tr><td colspan="2">字符串类型。用于标识适用于PDP的地址空间中的MT。如果该值为空或被省略，则TE在PDP启动过程中提供该值，否则，将请求动态地址。可以使用AT+CGPADDR读取分配的地址。</td></tr><tr><td colspan="2">整型。控制PDP数据是否需要压缩。（仅适用于SNDCP）（详细说明，请参考3GPP TS 44.065）</td></tr><tr><td>0</td><td>关闭（若省略则为默认值）</td></tr><tr><td>1</td><td>打开（制造商指定）</td></tr><tr><td>2</td><td>V.42bis</td></tr><tr><td>3</td><td>V.44（当前不支持）</td></tr><tr><td colspan="2">整型。控制PDP头部数据压缩。（详细说明，请参考3GPP TS 44.065和3GPP TS 25.323）</td></tr><tr><td>0</td><td>关闭（若省略则为默认值）</td></tr><tr><td>1</td><td>打开</td></tr><tr><td>2</td><td>RFC1144</td></tr><tr><td>3</td><td>RFC2507</td></tr><tr><td>4</td><td>RFC3095</td></tr><tr><td colspan="2">整型。控制MT/TA请求获取IPv4地址信息的方式</td></tr><tr><td>0</td><td>通过NAS信令获取IPv4地址</td></tr><tr><td>1</td><td>通过DHCP获取IPv4地址</td></tr><tr><td colspan="2">整型。PDP上下文的上下文激活请求类型。参见3GPP TS 24.301（subclause 6.5.1.2）和3GPP TS 24.008（subclause 10.5.6.17）。如果支持初始PDP上下文（subclause 10.1.0），则不允许为紧急承载服务分配&lt;cid&gt;=0。根据3GPP TS 24.008（subclause 4.2.4.2.2和4.2.5.1.4）和3GPP TS 24.301（subclause 5.2.2.3.3和5.2.3.2.2），必须为紧急承载服务建立单独的PDP上下文。</td></tr><tr><td colspan="2">整型。控制MT/TA获取P-CSCF地址的方式，详情请参考3GPP TS 24.229annex B和annex L。</td></tr></table>

0 不受 AT+CGDCONT 影响

1 优先通过NAS信令获取

2 优先通过 DHCP 获取

<IM_CN_Signalling_Flag_Ind> 

整型。向网络指示PDP上下文是否仅用于IM CN子系统相关的信令。

0 UE 指示 PDP 上下文不仅用于 IM CN 子系统相关的信令

1 UE 指示 PDP 上下文仅用于 IM CN 子系统相关的信令

# 备注

当前PDP上下文参数支持断电保存。

# 10.3. AT+CGQREQ 服务质量参数（请求的）

在MT激活PDP 上下文时，该命令允许MT 指定服务质量配置文件。

该设置命令指定上下文<cid>的配置文件。设置命令的一种特殊形式 AT+CGQREQ=<cid>会使上下文标识符<cid>请求的参数处于未定义状态。查询命令返回每一个已定义的上下文的当前配置。详细信息请参考 3GPP TS 23.107。

<table><tr><td colspan="2">AT+CGQREQ 服务质量参数（请求的）</td></tr><tr><td>测试命令
AT+CGQREQ=?</td><td>响应
+CGQREQ: &lt;PDP_type&gt;,(支持的&lt;precedence&gt;列表),(支持的&lt;delay&gt;列表),(支持的&lt;reliability&gt;列表),(支持的&lt;peak&gt;范列表),(支持的&lt;mean&gt;列表)
OK</td></tr><tr><td>查询命令
AT+CGQREQ?</td><td>响应
[+CGQREQ: &lt;cid&gt;,&lt;precedence&gt;,&lt;delay&gt;,&lt;reliability&gt;,&lt;p eak&gt;,&lt;mean}]
[+CGQREQ: &lt;cid&gt;,&lt;precedence&gt;,&lt;delay&gt;,&lt;reliability&gt;,&lt;p eak&gt;,&lt;mean}]
[...] OK</td></tr><tr><td>设置命令
AT+CGQREQ=&lt;cid&gt;[,&lt;precedence&gt;[, &lt;delay&gt;[,&lt;reliability&gt;[,&lt;peak&gt;[,&lt;mean ]]]]]</td><td>响应
OK
或者
ERROR
若错误与ME功能相关:</td></tr><tr><td></td><td>+CME ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>该命令立即生效;
参数配置不保存。</td></tr><tr><td>参考
3GPP TS 27.007</td><td></td></tr></table>

# 参数

<table><tr><td colspan="2">整型。特定PDP上下文的定义。(详情请参考AT+CGDCONT)</td></tr><tr><td colspan="2">字符串类型。指定分组数据协议类型。</td></tr><tr><td>"IP"</td><td>互联网协议版本4(IETF STD 5)</td></tr><tr><td>"PPP"</td><td>点对点协议(IETF STD 51)</td></tr><tr><td>"IPV6"</td><td>互联网协议版本6</td></tr><tr><td>"IPV4V6"</td><td>引入虚拟&lt;PDP_type&gt;处理双IP堆栈UE功能</td></tr><tr><td colspan="2">整型。优先等级。</td></tr><tr><td>0</td><td>网络订阅值</td></tr><tr><td>1</td><td>优先级高。服务优先级在2级和3级优先级之前</td></tr><tr><td>2</td><td>正常优先级。服务优先级在3级优先级之前</td></tr><tr><td>3</td><td>优先级低。继续保持服务</td></tr><tr><td colspan="2">整型。延迟类别。该参数定义通过网络传输SDU时发生的端到端传输延迟。详情请参考表5。</td></tr><tr><td>0</td><td>网络订阅值</td></tr><tr><td colspan="2">整型。依赖等级。</td></tr><tr><td>0</td><td>网络订阅值</td></tr><tr><td>1</td><td>无法解决数据丢失的非实时流量和对错误敏感的应用程序</td></tr><tr><td>2</td><td>能够解决非频繁数据丢失的非实时流量和对错误敏感的应用程序</td></tr><tr><td>3</td><td>能够解决数据丢失、GMM/SM和SMS的非实时流量和对错误敏感的应用程序</td></tr><tr><td>4</td><td>能够解决数据丢失的实时流量和对错误敏感的应用程序</td></tr><tr><td>5</td><td>能够解决数据丢失的实时流量和对错误无感的应用程序</td></tr><tr><td colspan="2">整型。峰值吞吐量等级,以每秒八位字节为单位。</td></tr><tr><td>0</td><td>网络订阅值</td></tr><tr><td>1</td><td>高达1000(8kbit/s)</td></tr><tr><td>2</td><td>高达2000(16kbit/s)</td></tr><tr><td>3</td><td>高达4000(32kbit/s)</td></tr><tr><td>4</td><td>高达8000(64kbit/s)</td></tr><tr><td>5</td><td>高达16000(128kbit/s)</td></tr><tr><td>6</td><td>高达32000(256kbit/s)</td></tr><tr><td>7</td><td>高达64000(512kbit/s)</td></tr><tr><td>8</td><td>高达128000(1024kbit/s)</td></tr><tr><td>9</td><td>高达256000(2048kbit/s)</td></tr><tr><td colspan="2">整型。平均吞吐量等级。以每小时八位字节为单位。</td></tr><tr><td>0</td><td>网络订阅值</td></tr><tr><td>1</td><td>100（约0.22 bit/s）</td></tr><tr><td>2</td><td>200（约0.44 bit/s）</td></tr><tr><td>3</td><td>500（约1.11 bit/s）</td></tr><tr><td>4</td><td>1000（约2.2 bit/s）</td></tr><tr><td>5</td><td>2000（约4.4 bit/s）</td></tr><tr><td>6</td><td>5000（约11.1 bit/s）</td></tr><tr><td>7</td><td>10000（约22 bit/s）</td></tr><tr><td>8</td><td>20000（约44 bit/s）</td></tr><tr><td>9</td><td>50000（约111 bit/s）</td></tr><tr><td>10</td><td>100000（约0.22 kbit/s）</td></tr><tr><td>11</td><td>200000（约0.44 kbit/s）</td></tr><tr><td>12</td><td>500000（约1.11 kbit/s）</td></tr><tr><td>13</td><td>1000000（约2.2 kbit/s）</td></tr><tr><td>14</td><td>2000000（约4.4 kbit/s）</td></tr><tr><td>15</td><td>5000000（约11.1 kbit/s）</td></tr><tr><td>16</td><td>10000000（约22 kbit/s）</td></tr><tr><td>17</td><td>20000000（约44 kbit/s）</td></tr><tr><td>18</td><td>50000000（约111 kbit/s）</td></tr><tr><td>31</td><td>Best effort</td></tr><tr><td>&lt;err&gt;</td><td>错误码。参考第12.5章。</td></tr></table>


表 5：延迟类别


<table><tr><td>SDU 大小</td><td>延迟类别</td><td>平均传输延迟</td><td>95%</td></tr><tr><td rowspan="4">128 个八位字节</td><td>1（预测）</td><td>&lt; 0.5</td><td>&lt; 1.5</td></tr><tr><td>2（预测）</td><td>&lt; 5</td><td>&lt; 25</td></tr><tr><td>3（预测）</td><td>&lt; 50</td><td>&lt; 250</td></tr><tr><td>4（Best effort）</td><td>未指定</td><td>-</td></tr><tr><td rowspan="4">1024 个八位字节</td><td>1（预测）</td><td>&lt; 0.5</td><td>&lt; 1.5</td></tr><tr><td>2（预测）</td><td>&lt; 5</td><td>&lt; 25</td></tr><tr><td>3（预测）</td><td>&lt; 50</td><td>&lt; 250</td></tr><tr><td>4（Best effort）</td><td>未指定</td><td>-</td></tr></table>

# 备注

部分软件版本不支持该命令，详情请咨询移远通信技术支持。

# 10.4. AT+CGQMIN 服务质量参数（最低可接受的）

该命令允许 TE 指定最低可接受的配置文件参数，当激活 PDP 上下文时，由 MT 根据协商的参数检查该最低可接受的配置文件。设置命令指定上下文标识符<cid>标识的上下文的参数。

设置命令的一种特殊形式 AT+CGQMIN=<cid>会使上下文标识符<cid>的最低可接受的配置文件处于未定义状态，此时将不会对协商的配置文件进行检查。查询命令返回每个已定义PDP上下文的当前配置。详情请参考 3GPP TS 23.107。

<table><tr><td colspan="2">AT+CGQMIN 服务质量参数（最低可接受的）</td></tr><tr><td>测试命令
AT+CGQMIN=?</td><td>响应
+CGQMIN: &lt;PDP_type&gt;,(支持的&lt;precedence&gt;列表),(支持的&lt;delay&gt;列表),(支持的&lt;reliability&gt;列表),(支持的&lt;peak&gt;列表),(支持的&lt;mean&gt;列表)
OK</td></tr><tr><td>查询命令
AT+CGQMIN?</td><td>响应
[+CGQMIN: &lt;cid&gt;,&lt;precedence&gt;,&lt;delay&gt;,&lt;reliability&gt;,&lt;p eak&gt;,&lt;mean&gt;] 
[+CGQMIN: &lt;cid&gt;,&lt;precedence&gt;,&lt;delay&gt;,&lt;reliability&gt;,&lt;p eak&gt;,&lt;mean&gt;] 
[...] 
OK</td></tr><tr><td>设置命令
AT+CGQMIN=&lt;cid&gt;[,&lt;precedence&gt;[,&lt; delay&gt;[,&lt;reliability&gt;[,&lt;peak&gt;[,&lt;mean] ]] ]]</td><td>响应
OK
或者
ERROR
若错误与ME功能相关:
+CME ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>该命令立即生效;
参数配置不保存。</td></tr><tr><td>参考
3GPP TS 27.007</td><td></td></tr></table>

# 参数

<table><tr><td colspan="2">整型。特定PDP上下文的定义。(详情请参考AT+CGDCONT)</td></tr><tr><td colspan="2">字符串类型。指定分组数据协议类型。</td></tr><tr><td>"IP"</td><td>互联网协议版本4(IETF STD 5)</td></tr><tr><td>"PPP"</td><td>点对点协议(IETF STD 51)</td></tr><tr><td>"IPV6"</td><td>互联网协议版本6</td></tr><tr><td>"IPV4V6"</td><td>引入虚拟&lt;PDP_type&gt;处理双IP堆栈UE功能</td></tr><tr><td colspan="2">整型。优先等级。</td></tr><tr><td>0</td><td>网络订阅值</td></tr><tr><td>1</td><td>优先级高。服务优先级在2级和3级优先级之前</td></tr><tr><td>2</td><td>正常优先级。服务优先级在3级优先级之前</td></tr><tr><td>3</td><td>优先级低。继续保持服务</td></tr><tr><td colspan="2">整型。延迟类别。该参数定义通过网络传输SDU时发生的端到端传输延迟。详情请参考表5。范围:0~4。单位:秒。</td></tr><tr><td>0</td><td>网络订阅值</td></tr><tr><td colspan="2">整型。依赖等级。</td></tr><tr><td>0</td><td>网络订阅值</td></tr><tr><td>1</td><td>无法解决数据丢失的非实时流量和对错误敏感的应用程序</td></tr><tr><td>2</td><td>能够解决非频繁数据丢失的非实时流量和对错误敏感的应用程序</td></tr><tr><td>3</td><td>能够解决数据丢失、GMM/SM和SMS的非实时流量和对错误敏感的应用程序</td></tr><tr><td>4</td><td>能够解决数据丢失的实时流量和对错误敏感的应用程序</td></tr><tr><td>5</td><td>能够解决数据丢失的实时流量和对错误无感的应用程序</td></tr><tr><td colspan="2">整型。峰值吞吐量等级,以每秒八位字节为单位。</td></tr><tr><td>0</td><td>网络订阅值</td></tr><tr><td>1</td><td>高达1000(8kbit/s)</td></tr><tr><td>2</td><td>高达2000(16kbit/s)</td></tr><tr><td>3</td><td>高达4000(32kbit/s)</td></tr><tr><td>4</td><td>高达8000(64kbit/s)</td></tr><tr><td>5</td><td>高达16000(128kbit/s)</td></tr><tr><td>6</td><td>高达32000(256kbit/s)</td></tr><tr><td>7</td><td>高达64000(512kbit/s)</td></tr><tr><td>8</td><td>高达128000(1024kbit/s)</td></tr><tr><td>9</td><td>高达256000(2048kbit/s)</td></tr><tr><td colspan="2">整型。平均吞吐量等级。以每小时八位字节为单位。</td></tr><tr><td>0</td><td>网络订阅值</td></tr><tr><td>1</td><td>100(约0.22bit/s)</td></tr><tr><td>2</td><td>200(约0.44bit/s)</td></tr><tr><td>3</td><td>500(约1.11bit/s)</td></tr><tr><td>4</td><td>1000(约2.2bit/s)</td></tr><tr><td>5</td><td>2000(约4.4bit/s)</td></tr><tr><td>6</td><td>5000(约11.1bit/s)</td></tr><tr><td>7</td><td>10000(约22bit/s)</td></tr><tr><td>8</td><td>20000(约44bit/s)</td></tr><tr><td>9</td><td>50 000（约111 bit/s）</td></tr><tr><td>10</td><td>100 000（约0.22 kbit/s）</td></tr><tr><td>11</td><td>200 000（约0.44 kbit/s）</td></tr><tr><td>12</td><td>500 000（约1.11 kbit/s）</td></tr><tr><td>13</td><td>1000 000（约2.2 kbit/s）</td></tr><tr><td>14</td><td>2 000 000（约4.4 kbit/s）</td></tr><tr><td>15</td><td>5 000 000（约11.1 kbit/s）</td></tr><tr><td>16</td><td>10 000 000（约22 kbit/s）</td></tr><tr><td>17</td><td>20 000 000（约44 kbit/s）</td></tr><tr><td>18</td><td>50 000 000（约111 kbit/s）</td></tr><tr><td>31</td><td>Best effort</td></tr><tr><td>&lt;err&gt;</td><td>错误码。参考第12.5章。</td></tr></table>

# 备注

部分软件版本不支持该命令，详情请咨询移远通信技术支持。

# 10.5. AT+CGEQREQ 3G 服务质量参数（请求的）

该命令允许TE 指定一个UMTS服务质量配置文件，该文件用于MT激活一个PDP 上下文。详情可以参考 3GPP TS 23.107。

<table><tr><td colspan="2">AT+CGEQREQ 3G服务质量参数（请求的）</td></tr><tr><td>测试命令
AT+CGEQREQ=?</td><td>响应
+CGEQREQ: &lt;PDP_type&gt;,(支持的&lt;PTraffic class&gt;列表),支持的&lt;Maximum bitrate UL&gt;列表),(支持的&lt;Maximum bitrate DL&gt;列表),(支持的&lt;Guaranteed bitrate UL&gt;列表),(支持的&lt;Guaranteed bitrate DL&gt;列表),(支持的&lt;Delivery order&gt;列表),(支持的&lt;Maximum SDU size&gt;列表),(支持的&lt;SDU error ratio&gt;列表),(支持的&lt;Residual bit error ratio&gt;列表),(支持的&lt;Delivery of erroneous SDUs&gt;列表),(支持的&lt;Transfer delay&gt;列表),(支持的&lt;Traffic handling priority&gt;列表),(支持的&lt;Source statistics descriptor&gt;列表),(支持的&lt;Signalling indication&gt;列表)
OK</td></tr><tr><td>查询命令
AT+CGEQREQ?</td><td>响应
[+CGEQREQ: &lt;cid&gt;,&lt;Traffic class&gt;,&lt;Maximum bitrate UL&gt;,&lt;Maximum bitrate DL&gt;,&lt;Guaranteed bitrate UL&gt;,&lt;Guaranteed bitrate DL&gt;,&lt;Delivery order&gt;,&lt;Maximum SDU size&gt;,&lt;SDU error ratio&gt;,&lt;Residual bit error ratio&gt;,</td></tr><tr><td></td><td>&lt;Delivery of erroneous SDUs&gt;,&lt;Transfer delay&gt;,&lt;Traffic handling priority&gt;,&lt;Source statistics descriptor&gt;,&lt;Signalling indication&gt;]
[...]OK</td></tr><tr><td>设置命令
AT+CGEQREQ=&lt;cid&gt;[,&lt;Traffic class&gt;[,&lt;Maximum bitrate UL&gt;[,&lt;Maximum bitrate DL&gt;[,&lt;Guaranteed bitrate UL&gt;[,&lt;Guaranteed bitrate DL&gt;[,&lt;Delivery order&gt;[,&lt;Maximum SDU size&gt;[,&lt;SDU error ratio&gt;[,&lt;Residual bit error or ratio&gt;[,&lt;Delivery of erroneous SDUs&gt;[,&lt;Transfer delay&gt;[,&lt;Traffic handling priority&gt;[,&lt;Source statistics descriptor&gt;[,&lt;Signalling indication]]]]]]]]]]]]]]]]]]]]]]]]]</td><td>响应
OK
或者
ERROR
若错误与ME功能相关:
+CME ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>该命令立即生效;
参数配置不保存。</td></tr><tr><td>参考
3GPP TS 27.007</td><td></td></tr></table>


参数


<table><tr><td colspan="3">整型。PDP上下文标识符，定义一个特定的PDP上下文。该参数是TE-MT接口的本地参数，在其他与PDP上下文相关的命令中使用。允许值的范围由测试命令返回（最小值为1）。</td></tr><tr><td colspan="3">字符串类型。指定分组数据协议类型。</td></tr><tr><td>"IP"</td><td colspan="2">互联网协议版本（IETF STD 5 [103])</td></tr><tr><td>"PPP"</td><td colspan="2">点对点协议（IETF STD 51）</td></tr><tr><td>"IPV6"</td><td colspan="2">互联网协议版本6</td></tr><tr><td>"IPV4V6"</td><td colspan="2">引入虚拟&lt;PDP_type&gt;处理双IP堆栈UE功能以下参数释义可参见3GPP TS 23.107。</td></tr><tr><td colspan="3">整型。UMTS承载服务优化的应用类型（参见3GPP TS24.008 subclause 10.5.6.5)。若指定该参数为会话类业务或流媒体业务，则应指定&lt;Maximum bitrate UL&gt;、&lt;Maximum bitrateDL&gt;、&lt;Guaranteed bitrate UL&gt;和&lt;Guaranteed bitrate DL&gt;。</td></tr><tr><td>0</td><td colspan="2">会话类业务</td></tr><tr><td>1</td><td colspan="2">流媒体业务</td></tr><tr><td>2</td><td colspan="2">交互类业务</td></tr><tr><td>3</td><td colspan="2">背景类业务</td></tr><tr><td></td><td colspan="2">4 订阅值</td></tr><tr><td>&lt;Maximum bitrate UL&gt;</td><td colspan="2">整型。一次 SAP 中，上行最大比特率（单位：kbits/s）。32 kbit/s的比特率为32（如AT+CGEQREQ=,...,32,...）。范围：0~256000。</td></tr><tr><td></td><td colspan="2">0 订阅值</td></tr><tr><td></td><td colspan="2">0~64</td></tr><tr><td></td><td>64~568</td><td>（值必须是8的倍数）</td></tr><tr><td></td><td>568~8640</td><td>（值必须是64的倍数）</td></tr><tr><td></td><td>8640~16000</td><td>（值必须是100的倍数）</td></tr><tr><td></td><td>16000~128000</td><td>（值必须是1000的倍数）</td></tr><tr><td></td><td>128000~256000</td><td>（值必须是2000的倍数）</td></tr><tr><td>&lt;Maximum bitrate DL&gt;</td><td colspan="2">整型。一次 SAP 中，下行最大比特率（单位：kbits/s）。32 kbit/s的比特率为32（如AT+CGEQREQ=,...,32,...）。范围：0~256000。</td></tr><tr><td></td><td colspan="2">0 订阅值</td></tr><tr><td></td><td colspan="2">0~64</td></tr><tr><td></td><td>64~568</td><td>（值必须是8的倍数）</td></tr><tr><td></td><td>568~8640</td><td>（借必须是64的倍数）</td></tr><tr><td></td><td>8640~16000</td><td>（值必须是100的倍数）</td></tr><tr><td></td><td>16000~128000</td><td>（值必须是1000的倍数）</td></tr><tr><td></td><td>128000~256000</td><td>（值必须是2000的倍数）</td></tr><tr><td>&lt;Guaranteed bitrate UL&gt;</td><td colspan="2">整型。一次 SAP 中（只要有数据传输），上行可保证比特率（单位：kbits/s）。例如：32 kbit/s的比特率为32（如AT+CGEQREQ=,...,32,...）。范围：0~256000。</td></tr><tr><td></td><td colspan="2">0 订阅值</td></tr><tr><td></td><td colspan="2">0~64</td></tr><tr><td></td><td>64~568</td><td>（值必须是8的倍数）</td></tr><tr><td></td><td>568~8640</td><td>（值必须是64的倍数）</td></tr><tr><td></td><td>1</td><td>有顺序性</td></tr><tr><td></td><td>2</td><td>订阅值</td></tr><tr><td>&lt;Maximum SDU size&gt;</td><td colspan="2">整型。(1、2、3、...。八位字节格式下允许的最大SDU长度。0 表示请求订阅值。(参见3GPP TS 24.008 subclause 10.5.6.5)。</td></tr><tr><td></td><td>0</td><td>订阅值</td></tr><tr><td></td><td>10~520</td><td>(该值需为10的倍数)</td></tr><tr><td></td><td>1520</td><td></td></tr><tr><td>&lt;SDU error ratio&gt;</td><td colspan="2">字符串类型。表示丢失或检测到的 SDU误码率目标值。SDU误码率仅针对符合的流量定义。该值指定为“mEe”。例如:若目标 SDU错误率为5×10-3,则可以将其设置为"5E3"(例如 AT+CGEQREQ=,...,"5E3",...)。</td></tr><tr><td></td><td>"0E0"</td><td>订阅值</td></tr><tr><td></td><td>"1E1"</td><td></td></tr><tr><td></td><td>"1E2"</td><td></td></tr><tr><td></td><td>"7E3"</td><td></td></tr><tr><td></td><td>"1E3"</td><td></td></tr><tr><td></td><td>"1E4"</td><td></td></tr><tr><td></td><td>"1E5"</td><td></td></tr><tr><td></td><td>"1E6"</td><td></td></tr><tr><td>&lt;Residual bit error ratio&gt;</td><td colspan="2">字符串类型。表示传输的 SDU中未检测到的误码率目标值。如果没有请求错误检测,残余误码率表示传输的 SDU中的误码率。该值指定为“mEe”。例如:若目标残余误码率为5×10-3,则将其设置为"5E3"(例如AT+CGEQREQ=,...,"5E3",...)</td></tr><tr><td></td><td>"0E0"</td><td>订阅值</td></tr><tr><td></td><td>"5E2"</td><td></td></tr><tr><td></td><td>"1E2"</td><td></td></tr><tr><td></td><td>"5E3"</td><td></td></tr><tr><td></td><td>"4E3"</td><td></td></tr><tr><td></td><td>"1E3"</td><td></td></tr><tr><td></td><td>"1E4"</td><td></td></tr><tr><td></td><td>"1E5"</td><td></td></tr><tr><td></td><td>"1E6"</td><td></td></tr><tr><td></td><td>"6E8"</td><td></td></tr><tr><td>&lt;Delivery of erroneous SDUs&gt;</td><td colspan="2">整型。表示是否发送检测到的错误的 SDU。(参见3GPP TS 24.008 subclause 10.5.6.5)。</td></tr><tr><td></td><td>0</td><td>不发送</td></tr><tr><td></td><td>1</td><td>发送</td></tr><tr><td></td><td>2</td><td>未检测</td></tr><tr><td></td><td>3</td><td>订阅值</td></tr><tr><td>&lt;Transfer delay&gt;</td><td colspan="2">整型。(0、1、2、...。表示将一个SAP的SDU请求传输至另一个SAP的目标时间。单位:毫秒。若参数设为0,则将请求订阅值(参见3GPP TS 24.008 subclause 10.5.6.5)。</td></tr><tr><td></td><td>0</td><td>订阅值</td></tr><tr><td></td><td>100~150</td><td>(该值需为10的倍数)</td></tr></table>

<table><tr><td></td><td>200~950 (该值需为50的倍数)</td></tr><tr><td></td><td>1000~4000 (该值需为100的倍数)</td></tr><tr><td>&lt;Traffic handling priority&gt;</td><td>整型。(1、2、3、...。与其他承载的SDU相比,处理属于UMTS 承载的所有SDU的优先级。若参数设为0,则将请求订阅值(参见 3GPP TS 24.008 subclause 10.5.6.5)。</td></tr><tr><td></td><td>0 订阅值</td></tr><tr><td></td><td>1</td></tr><tr><td></td><td>2</td></tr><tr><td></td><td>3</td></tr><tr><td>&lt;Source statistics descriptor&gt;</td><td>整型。指定PDP上下文提交的SDU的特性。</td></tr><tr><td></td><td>0 未知的SDU特性</td></tr><tr><td></td><td>1 基于源语的SDU特性</td></tr><tr><td>&lt;Signalling indication&gt;</td><td>整型。指定PDP上下文提交的SDU的信令内容。</td></tr><tr><td></td><td>0 PDP上下文未针对信令进行优化</td></tr><tr><td></td><td>1 PDP上下文针对信令进行了优化</td></tr><tr><td>&lt;err&gt;</td><td>错误码。参考第12.5章。</td></tr></table>

# 备注

部分软件版本不支持该命令，详情请咨询移远通信技术支持。

# 10.6. AT+CGEQMIN 3G 服务质量参数（最低可接受）

该命令允许 TE 指定最低可接受的参数，由 MT 根据建立和修改 PDP 上下文过程中返回的协商参数进行检查。详情请参考 3GPP TS 23.107。

<table><tr><td colspan="2">AT+CGEQMIN 3G服务质量参数（最低可接受）</td></tr><tr><td>测试命令</td><td>响应</td></tr><tr><td>AT+CGEQMIN=?</td><td>+CGEQMIN: &lt;PDP_type&gt;,(支持的&lt;Traffic class&gt;列表),(支持的&lt;Maximum bitrate UL&gt;列表),(支持的&lt;Maximum bitrate DL&gt;列表),(支持的&lt;Guaranteed bitrate UL&gt;列表),(支持的&lt;Guaranteed bitrate DL&gt;列表),(支持的&lt;Maximum SDU size&gt;列表),(支持的&lt;SDU error ratio&gt;列表),(支持的&lt;Residual bit error ratio&gt;列表),(支持的&lt;Delivery of erroneous SDUs&gt;列表),(支持的&lt;Transfer delay&gt;列表),(支持的&lt;Traffic handling priority&gt;列表),(支持的&lt;Source statistics descriptor&gt;列表),(支持的&lt;Signalling indication&gt;列表)OK</td></tr><tr><td>查询命令</td><td>响应</td></tr><tr><td>AT+CGEQMIN?</td><td>[+CGEQMIN: &lt;cid&gt;,&lt;Traffic class&gt;,&lt;Maximum bitrate U L&gt;,&lt;Maximum bitrate DL&gt;,&lt;Guaranteed bitrate UL&gt;,&lt;Guaranteed bitrate DL&gt;,&lt;Delivery order&gt;,&lt;Maximum SD U size&gt;,&lt;SDU error ratio&gt;,&lt;Residual bit error ratio&gt;,&lt; Delivery of erroneous SDUs&gt;,&lt;Transfer delay&gt;,&lt;Traffic handling priority&gt;,&lt;Source statistics descriptor&gt;,&lt;Signalling indication&gt;]</td></tr><tr><td></td><td>[...]</td></tr><tr><td></td><td>OK</td></tr><tr><td>设置命令</td><td>响应</td></tr><tr><td>AT+CGEQMIN=&lt;cid&gt;[,&lt;Traffic class&gt; [,&lt;Maximum bitrate UL&gt;[,&lt;Maximum bitrate DL&gt;[,&lt;Guaranteed bitrate U L&gt;[,&lt;Guaranteed bitrate DL&gt;[,&lt;Deliv ery order&gt;[,&lt;Maximum SDU size&gt;[,&lt;SDU error ratio&gt;[,&lt;Residual bit erro r ratio&gt;[,&lt;Delivery of erroneous SD Us&gt;[,&lt;Transfer delay&gt;[,&lt;Traffic hand ling priority&gt;[,&lt;Source statistics descriptor&gt;[,&lt;Signalling indication]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]}}</td><td></td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>该命令立即生效; 参数配置不保存。</td></tr><tr><td>参考</td><td></td></tr><tr><td>3GPP TS 27.007</td><td></td></tr></table>


Parameter


<table><tr><td colspan="2">整型。PDP上下文标识符，定义一个特定的PDP上下文。该参数是TE-MT接口的本地参数，在其他与PDP上下文相关的命令中使用。允许值的范围由测试命令返回（最小值为1）。</td></tr><tr><td colspan="2">字符串类型。指定分组数据协议类型。</td></tr><tr><td>&quot;IP&quot;</td><td>互联网协议版本（IETF STD 5 [103])</td></tr><tr><td>&quot;PPP&quot;</td><td>点对点协议（IETF STD 51）</td></tr><tr><td>&quot;IPV6&quot;</td><td>互联网协议版本6</td></tr><tr><td>&quot;IPV4V6&quot;</td><td>引入虚拟&lt;PDP_type&gt;处理双IP堆栈UE功能</td></tr><tr><td colspan="2">以下参数释义可参见3GPP TS 23.107。</td></tr><tr><td colspan="2">整型。UMTS承载服务优化的应用类型（参见3GPP TS24.008 subclause 10.5.6.5)。若指定该参数为会话类业务或流媒体业务，则应指定&lt;Maximum bitrate UL&gt;、&lt;Maximum bitrate DL&gt;、</td></tr></table>

<table><tr><td></td><td colspan="2">&lt;Guaranteed bitrate UL&gt;和&lt;Guaranteed bitrate DL&gt;。</td></tr><tr><td></td><td>0</td><td>会话类业务</td></tr><tr><td></td><td>1</td><td>流媒体业务</td></tr><tr><td></td><td>2</td><td>交互类业务</td></tr><tr><td></td><td>3</td><td>背景类业务</td></tr><tr><td></td><td>4</td><td>订阅值</td></tr><tr><td>&lt;Maximum bitrate UL&gt;</td><td colspan="2">整型。一次 SAP 中，上行最大比特率（单位：kbits/s）。32 kbit/s的比特率为32（如AT+CGEQREQ=...,32,...）。范围：0~256000。</td></tr><tr><td></td><td>0</td><td>订阅值</td></tr><tr><td></td><td>0~64</td><td></td></tr><tr><td></td><td>64~568</td><td>（值必须是8的倍数）</td></tr><tr><td></td><td>568~8640</td><td>（值必须是64的倍数）</td></tr><tr><td></td><td>8640~16000</td><td>（值必须是100的倍数）</td></tr><tr><td></td><td>16000~128000</td><td>（值必须是1000的倍数）</td></tr><tr><td></td><td>128000~256000</td><td>（值必须是2000的倍数）</td></tr><tr><td>&lt;Maximum bitrate DL&gt;</td><td colspan="2">整型。一次 SAP 中，下行最大比特率（单位：kbits/s）。32 kbit/s的比特率为32（如AT+CGEQREQ=...,32,...）。范围：0~256000。</td></tr><tr><td></td><td>0</td><td>订阅值</td></tr><tr><td></td><td>0~64</td><td></td></tr><tr><td></td><td>64~568</td><td>（值必须是8的倍数）</td></tr><tr><td></td><td>568~8640</td><td>（值必须64的倍数）</td></tr><tr><td></td><td>8640~16000</td><td>（值必须是100的倍数）</td></tr><tr><td></td><td>16000~128000</td><td>（值必须是1000的倍数）</td></tr><tr><td></td><td>128000~256000</td><td>（值必须是2000的倍数）</td></tr><tr><td>&lt;Guaranteed bitrate UL&gt;</td><td colspan="2">整型。一次 SAP 中（只要有数据传输），上行可保证比特率（单位：kbits/s）。例如：32kbit/s的比特率为32（如AT+CGEQREQ=...,32,...）。范围：0~256000。</td></tr><tr><td></td><td>0</td><td>订阅值</td></tr><tr><td></td><td>0~64</td><td></td></tr><tr><td></td><td>64~568</td><td>（值必须是8的倍数）</td></tr><tr><td></td><td>568~8640</td><td>（值必须是64的倍数）</td></tr><tr><td></td><td>86.40~16000</td><td>（值必须是100的倍数）</td></tr><tr><td></td><td>16000~128000</td><td>（值必须是1000的倍数）</td></tr><tr><td></td><td>128000~256000</td><td>（值必须是2000的倍数）</td></tr><tr><td>&lt;Guaranteed bitrate DL&gt;</td><td colspan="2">整型。一次 SAP 中（只要有数据传输），下行可保证比特率（单位：kbits/s）。例如：32kbit/s的比特率为32（如AT+CGEQREQ=...,32,...）。范围：0~256000。</td></tr><tr><td></td><td>0</td><td>订阅值</td></tr><tr><td></td><td>0~64</td><td></td></tr><tr><td></td><td>64~568</td><td>（值必须是8的倍数）</td></tr><tr><td></td><td>568~8640</td><td>（值必须是64的倍数）</td></tr><tr><td></td><td>86.40~16000</td><td>（值必须是100的倍数）</td></tr></table>

<table><tr><td rowspan="6">&lt;Delivery order&gt;</td><td>16000~128000 (值必须是1000的倍数)</td></tr><tr><td>128000~256000 (值必须是2000的倍数)</td></tr><tr><td>整型。表示UMTS承载是否按照顺序发送SDU(参见3GPP TS 24.008 subclause 10.5.6.5)</td></tr><tr><td>0 无顺序性</td></tr><tr><td>1 有顺序性</td></tr><tr><td>2 订阅值</td></tr><tr><td rowspan="4">&lt;Maximum SDU size&gt;</td><td>整型。(1、2、3、...。八位字节格式下允许的最大SDU长度。0 表示请求订阅值。(参见3GPP TS 24.008 subclause 10.5.6.5)。</td></tr><tr><td>0 订阅值</td></tr><tr><td>10~520 (该值需为10的倍数)</td></tr><tr><td>1520</td></tr><tr><td rowspan="9">&lt;SDU error ratio&gt;</td><td>字符串类型。表示丢失或检测到的SDU误码率目标值。SDU误码率仅针对符合的流量定义。该值指定为“mEe”。例如:若目标SDU错误率为5×10-3,则可以将其设置为"5E3"(例如AT+CGEQREQ=,...,"5E3",...)。</td></tr><tr><td>"0E0" 订阅值</td></tr><tr><td>"1E2"</td></tr><tr><td>"7E3"</td></tr><tr><td>"1E3"</td></tr><tr><td>"1E4"</td></tr><tr><td>"1E5"</td></tr><tr><td>"1E6"</td></tr><tr><td>"1E1"</td></tr><tr><td rowspan="11">&lt;Residual bit error ratio&gt;</td><td>字符串类型。表示传输的SDU中未检测到的误码率目标值。如果没有请求错误检测,残余误码率表示传输的SDU中的误码率。该值指定为“mEe”。例如:若目标残余误码率为5×10-3,则将其设置为"5E3"(例如AT+CGEQREQ=,...,"5E3",...)</td></tr><tr><td>"0E0" 订阅值</td></tr><tr><td>"5E2"</td></tr><tr><td>"1E2"</td></tr><tr><td>"5E3"</td></tr><tr><td>"4E3"</td></tr><tr><td>"1E3"</td></tr><tr><td>"1E4"</td></tr><tr><td>"1E5"</td></tr><tr><td>"1E6"</td></tr><tr><td>"6E8"</td></tr><tr><td rowspan="5">&lt;Delivery of erroneous SDUs&gt;</td><td>整型。表示是否发送检测到的错误的SDU。(参见3GPP TS 24.008 subclause 10.5.6.5)。</td></tr><tr><td>0 不发送</td></tr><tr><td>1 发送</td></tr><tr><td>2 未检测</td></tr><tr><td>3 订阅值</td></tr><tr><td rowspan="5">&lt;Transfer delay&gt;</td><td>整型。(0、1、2、...。表示将一个SAP的SDU请求传输至另一个SAP的目标时间。单位:毫秒。若参数设为0,则将请求订阅值(参见3GPP TS 24.008 subclause 10.5.6.5)。</td></tr><tr><td>0 订阅值</td></tr><tr><td>100~150 (该值需为10的倍数)</td></tr><tr><td>200~950 (该值需为50的倍数)</td></tr><tr><td>1000~4000 (该值需为100的倍数)</td></tr><tr><td rowspan="5">&lt;Traffic handling priority&gt;</td><td>整型。(1、2、3、...。与其他承载的SDU相比,处理属于UMTS承载的所有SDU的优先级。若参数设为0,则将请求订阅值(参见3GPP TS 24.008 subclause 10.5.6.5)。</td></tr><tr><td>0 订阅值</td></tr><tr><td>1</td></tr><tr><td>2</td></tr><tr><td>3</td></tr><tr><td rowspan="3">&lt;Source statistics descriptor&gt;</td><td>整型。指定PDP上下文提交的SDU的特性。</td></tr><tr><td>0 未知的SDU特性</td></tr><tr><td>1 基于源语的SDU特性</td></tr><tr><td rowspan="3">&lt;Signalling indication&gt;</td><td>整型。指定PDP上下文提交的SDU的信令内容。</td></tr><tr><td>0 PDP上下文未针对信令进行优化</td></tr><tr><td>1 PDP上下文针对信令进行了优化</td></tr><tr><td>&lt;err&gt;</td><td>错误码。参考第12.5章。</td></tr></table>

# 备注

部分软件版本不支持该命令，详情请咨询移远通信技术支持。

# 10.7. AT+CGACT PDP 上下文激活/去激活

该设置命令用于激活或去激活指定的 PDP 上下文。命令设置完成后，MT 保持 V.250 命令状态。若任意 PDP 上下文已经进入请求状态，那么该上下文状态保持不变；在执行激活命令时，如果 MT没有附着PS，则 MT 会先进行PS 附着，然后尝试激活指定的上下文。如果无<cid>指定激活或去激活命令时，将会激活或去激活所有定义的上下文。

<table><tr><td colspan="2">AT+CGACT PDP上下文激活/去激活</td></tr><tr><td>测试命令
AT+CGACT=?</td><td>响应
+CGACT: (支持的 state&gt;列表)
OK</td></tr><tr><td>查询命令
AT+CGACT?</td><td>响应
+CGACT: [&lt;cid&gt;,&lt;state&gt;[&lt;CR&gt;&lt;LF&gt;
+CGACT: [&lt;cid&gt;,&lt;state&gt;...]</td></tr><tr><td></td><td>OK</td></tr><tr><td rowspan="2">设置命令
AT+CGACT=&lt;state&gt;,&lt;cid&gt;</td><td>响应
OK
或者
ERROR</td></tr><tr><td>若出现与ME功能相关的错误:
+CME ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>150秒，取决于网络状态</td></tr><tr><td>特性说明</td><td>该命令立即生效;
参数配置不保存。</td></tr><tr><td>参考
3GPP TS 27.007</td><td></td></tr></table>

# 参数

```txt
整型。PDP上下文激活状态。0 去激活1 激活设置命令中其它值为预留值，设置后将返回ERROR。  
整型。指定PDP上下文的定义。（详情请参考AT+CGDCONT）。<err> 错误码。参考第12.5章。
```

# 举例

```txt
AT+CGDCONT=1,"IP","UNINET" //定义PDP上下文。  
OK  
AT+CGACT=1,1 //激活PDP。  
OK  
AT+CGACT=0,1 //去激活PDP。  
OK
```

# 10.8. AT+CGDATA 进入数据传输状态

执行设置命令后，MT 将使用一种或多种分组域 PDP 类型进行操作，使 TE 与网络之间建立通信，可能也会包括进行 PS 附着及一个或多个 PDP 上下文激活操作。MT 不会处理 AT 命令行中 AT+CGDATA 之后的命令。

若 MT无法接收<L2P>的值，将返回ERROR 或+CME ERROR。若可以接收，MT将返回中间结果代码CONNECT 并进入V.250在线数传状态。数据传输完成且第二层协议终止流程已成功完成后，将重新进

入命令状态，MT 将返回最终结果代码 OK。

<table><tr><td colspan="2">AT+CGDATA 进入数据传输状态</td></tr><tr><td>测试命令
AT+CGDATA=?</td><td>响应
+CGDATA: (支持的&lt;L2P&gt;列表)
OK</td></tr><tr><td>设置命令
AT+CGDATA=&lt;L2P&gt;[,&lt;cid&gt;[,&lt;cid&gt;[,...]]</td><td>响应
CONNECT
或者
ERROR
若出现与ME功能相关的错误:
+CME ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>-</td></tr><tr><td>参考
3GPP TS 27.007</td><td></td></tr></table>

# 参数

```txt
<2P> 字符串类型。TE和MT间使用的第二层协议。 PPP PDP的点对点协议（例如IP） 不支持其他值，若配置为其他值，将返回ERROR。 <cid> 整型。特定PDP上下文的定义。（详情请参考AT+CGDCONT） <err> 错误码。参考第12.5章。
```

# 10.9. AT+CGPADDR 显示 PDP 地址

该设置命令返回指定上下文标识符的 PDP 地址列表。若未指定<cid>，则返回所有已定义上下文的地址。

<table><tr><td colspan="2">AT+CGPADDR 显示 PDP 地址</td></tr><tr><td>测试命令
AT+CGPADDR=?</td><td>响应
+CGPADDR: (支持的已定义的(cid&gt;列表)
OK</td></tr><tr><td>设置命令
AT+CGPADDR[=&lt;cid&gt;[,&lt;cid&gt;[,...]]]</td><td>响应
+CGPADDR: &lt;cid&gt;,&lt;PDP_addr&gt;
[+CGPADDR: &lt;cid&gt;,&lt;PDP_addr&gt;[...]]</td></tr><tr><td></td><td>OK
或者
ERROR</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>-</td></tr><tr><td>参考
3GPP TS 27.007</td><td></td></tr></table>

# 参数

```txt
<cid> 整型。特定PDP上下文的定义。（详情请参考AT+CGDCONT)。  
<PDP_addr> 字符串类型。PDP地址，用于在适用于PDP的地址空间中识别TE。地址可以为静态或动态：静态地址在定义上下文时由AT+CGDCONT设置。动态地址在上一次PDP上下文激活（使用了<cid>指定的上下文定义）期间分配。若无可用的地址，则省略<PDP_addr>。
```

# 备注

```txt
IPV6 地址在没有获取到前缀的情况下，会以 FE80+后缀的形式显示（例如：FE80::1），是链路本地地址，不能在路由器之间传递。
```

# 举例

```txt
AT+CGDCONT=1,"IP","UNINET" //定义PDP上下文 OK  
AT+CGACT=1,1 //激活PDP OK  
AT+CGPADDR=1 //显示PDP地址 +CGPADDR:1,"10.76.51.180"  
OK
```

# 10.10. AT+CGCLASS GPRS 移动站点等级

该命令使MT 按照指定的操作模式进行操作。详情请参考 3GPP TS 23.060。

<table><tr><td colspan="2">AT+CGCLASS GPRS移动站点等级</td></tr><tr><td rowspan="2">测试命令
AT+CGCLASS=?</td><td>响应
+CGCLASS: (支持的&lt;class&gt;列表)</td></tr><tr><td>OK</td></tr><tr><td rowspan="2">查询命令
AT+CGCLASS?</td><td>响应
+CGCLASS: &lt;class&gt;</td></tr><tr><td>OK</td></tr><tr><td rowspan="2">设置命令
AT+CGCLASS=&lt;class&gt;</td><td>响应
OK
或者
ERROR</td></tr><tr><td>若错误与ME相关:
+CME ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>该命令立即生效;
参数配置自动保存。</td></tr><tr><td>参考
3GPP TS 27.007</td><td></td></tr></table>

# 参数

<table><tr><td>&lt;class&gt;</td><td>字符串类型。GPRS移动等级（功能按降序排列）</td></tr><tr><td></td><td>&quot;A&quot; Class-A操作模式（A/Gb模式）或CS/PS操作模式（lu模式）（最高级操作模式）</td></tr><tr><td>&lt;err&gt;</td><td>错误码。参考第12.5章。</td></tr></table>

# 备注

部分软件版本不支持该命令，详情请咨询移远通信技术支持。

# 10.11. AT+CGREG PS 域网络注册状态

该命令用于查询PS 域网络注册状态并控制非请求结果码上报：

⚫ $\mathbf { \ c n > = } 1$ 时，控制 URC +CGREG: <stat>的上报，该 URC 表示 PS 域网络注册状态的变化。

⚫ <n>=2 时，控制 URC +CGREG: <stat>[,<lac>,<ci>[,<AcT>]]的上报，该 URC 表示 PS 域的网络

小区的变化。

<table><tr><td colspan="2">AT+CGREG PS域网络注册状态</td></tr><tr><td rowspan="2">测试命令
AT+CGREG=?</td><td>响应
+CGREG: (支持的&lt;n&gt;列表)</td></tr><tr><td>OK</td></tr><tr><td rowspan="2">查询命令
AT+CGREG?</td><td>响应
+CGREG: &lt;n&gt;,&lt;stat&gt;[,&lt;lac&gt;,&lt;ci&gt;[,&lt;AcT&gt;]]</td></tr><tr><td>OK</td></tr><tr><td rowspan="2">设置命令
AT+CGREG[=&lt;n&gt;]</td><td>响应
OK</td></tr><tr><td>或者
ERROR</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>该命令立即生效;
执行AT&amp;W后将保存参数配置。</td></tr><tr><td>参考
3GPP TS 27.007</td><td></td></tr></table>

# 参数

<table><tr><td colspan="2">整型。控制指定 URC 的上报。</td></tr><tr><td>0</td><td>禁止上报网络注册 URC</td></tr><tr><td>1</td><td>允许上报网络注册 URC +CGREG: &lt;stat&gt;</td></tr><tr><td>2</td><td>允许上报网络注册和位置信息 URC: +CGREG: [,,&lt;lac&gt;,&lt;ci&gt;[,&lt;AcT&gt;]]</td></tr><tr><td colspan="2">整型。网络注册状态。</td></tr><tr><td>0</td><td>未注册。MT 当前未搜索待注册的运营商。UE 处于 GMM 状态 GMM-NULL 或 GMM-DEREGISTERED-INITIATED。网络服务被禁用，但允许用户请求附着网络</td></tr><tr><td>1</td><td>已注册，归属地网络。UE 处于归属地 PLMN 的 GMM 状态 GMM-REGISTERED 或 GMM-Routing-AREA-UPDATING-INITIATED INITIATED</td></tr><tr><td>2</td><td>未注册，但 MT 当前正尝试附着或搜索网络以进行注册。UE 处于 GMM 状态 GMM-DEREGISTERED 或 GMM-REGISTERED-INITIATED。网络服务已使能，但允许的 PLMN 当前不可用。UE 将会在允许的 PLMN 可用时开始附着网络</td></tr><tr><td>3</td><td>注册被拒绝。UE 处于 GMM 状态 GMM-NULL。网络服务为禁用状态且不允许用户请求附着网络</td></tr><tr><td>4</td><td>未知</td></tr><tr><td>5</td><td>已注册，漫游状态</td></tr><tr><td colspan="2">字符串类型。十六进制格式的两字节位置区号（例如：&quot;00C3&quot;等价于十进制的 195）。</td></tr><tr><td colspan="2">字符串类型。十六进制格式的 16 位（GSM）或 28 位（UMTS/LTE）小区 ID。</td></tr><tr><td colspan="2">整型。已选网络制式。</td></tr></table>

```csv
0 GSM  
2 UTRAN  
3 GSM W/EGPRS  
4 UTRAN W/HSDPA  
5 UTRAN W/HSUPA  
6 UTRAN W/HSDPA 和 HSUPA  
7 E-UTRAN
```


举例


```txt
AT+CGREG=2  
OK  
AT+CGATT=0  
OK  
+CGREG: 2  
AT+CGATT=1  
OK  
+CGREG: 1, "D504", "80428B5", 7 
```

# 10.12. AT+CGEREP 分组域事件上报

在某些事件发生在分组域 MT 或网络中的情况下，该设置命令启用/禁用从 MT 发送非请求结果码+CGEV: XXX 至 TE。<mode>控制该命令指定的非请求结果码的流程。当<mode> ${ \boldsymbol { \cdot } } = 1$ 或 2 时，<bfr>控制缓存的主动上报行为策略。

<table><tr><td colspan="2">AT+CGEREP 分组域事件上报</td></tr><tr><td>测试命令
AT+CGEREP=?</td><td>响应
+CGEREP: (支持的&lt;mode&gt;列表), (支持的&lt;bfr&gt;列表) 
OK</td></tr><tr><td>查询命令
AT+CGEREP?</td><td>响应
+CGEREP: &lt;mode&gt;, &lt;bfr&gt; 
OK</td></tr><tr><td>设置命令
AT+CGEREP=&lt;mode&gt;[, &lt;bfr&gt;]</td><td>响应
OK
或者
ERROR</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>该命令立即生效；
参数配置不保存。</td></tr><tr><td>参考
3GPP TS 27.007</td><td></td></tr></table>

# 参数

<table><tr><td colspan="2">整型。控制该命令中指定的非请求结果码的处理。</td></tr><tr><td colspan="2">0 缓存MT中的非请求结果码；若MT结果码缓存已满，最早的非请求结果码将被丢弃。</td></tr><tr><td colspan="2">结果码将不会转发至TE</td></tr><tr><td colspan="2">1 当MT-TE间的链路被占用（例如：在线数据模式下），丢弃非请求结果码。否则，直接转发给TE</td></tr><tr><td colspan="2">2 当MT-TE间的链路被占用（例如：在线数据模式下），缓存MT中的非请求结果码，并当链路可用时发送所有缓存的非请求结果码至TE。否则，直接转发至TE</td></tr><tr><td colspan="2">整型。控制缓存代码。</td></tr><tr><td colspan="2">0 当&lt;mode&gt;为1或2时，清除了此命令定义的非请求结果码的MT缓存。</td></tr><tr><td colspan="2">1 当&lt;mode&gt;为1或2时，在此命令中定义的非请求结果码的MT缓存被发送至TE（返回OK后发送）。</td></tr></table>

# 备注

非请求结果码及其对应的事件定义如下：

1. +CGEV: REJECT <PDP_type>,<PDP_addr>：当MT无法通过非请求结果码+CRING将PDP上下文激活事件上报TE且MT被自动拒绝时将向网络请求激活PDP上下文。备注：该事件不适用于EPS。

2. +CGEV: NW REACT <PDP_type>,<PDP_addr>,[<cid>]：网络已经请求上下文重新激活。若MT已知悉，则会提供用于重新激活上下文的<cid>。备注：该事件不适用于EPS。

3. +CGEV: NW DEACT <PDP_type>,<PDP_addr>,[<cid>]：网络强制去激活上下文。若MT知悉<cid>，则会提供用于激活上下文的<cid>。

4. +CGEV: ME DEACT <PDP_type>,<PDP_addr>,[<cid>]：移动终端已强制去激活了上下文。若MT已知悉，则会提供用于激活上下文的<cid>。

5. +CGEV: NW DETACH：网络已强制去附着分组域，表示已经去激活所有的已激活的上下文。去激活的上下文不会分开上报。

6. +CGEV: ME DETACH：移动终端已强制去附着分组域，表示已经去激活所有的已激活的上下文。去激活的上下文不会分开上报。

7. +CGEV: NW CLASS <class>：网络已强制更换MS等级，且上报最高可用级别。（详情请参考AT+CGCLASS）。

8. +CGEV: ME CLASS <class>：移动终端已强制更换MS等级，且上报最高可用级别。（详情请参考AT+CGCLASS）。

9. +CGEV:ME PDN ACT <cid>：已激活上下文。该上下文表示LTE的PDN连接或GSM/UMTS的第个PDP上下文。

10. +CGEV:ME PDN DEACT <cid>：去激活上下文。该上下文表示LTE的PDN连接或GSM/UMTS的第

一个PDP上下文。

# 举例

```csv
AT+CGEREP=?  
+CGEREP: (0-2), (0,1)  
OK  
AT+CGEREP?  
+CGEREP: 0,0  
OK 
```

# 10.13. AT+CGSMS 选择 MO 短消息服务

该命令用于指定MT用于发送 MO（移动终端）短消息的服务或优选服务。

<table><tr><td colspan="2">AT+CGSMS 选择 MO 短消息服务</td></tr><tr><td>测试命令
AT+CGSMS=?</td><td>响应
+CGSMS: (当前可用的.service&gt;列表)
OK</td></tr><tr><td>查询命令
AT+CGSMS?</td><td>响应
+CGSMS: &lt;service&gt;
OK</td></tr><tr><td>设置命令
AT+CGSMS=[&lt;service&gt;]</td><td>响应
OK
若错误与 ME 相关:
+CME ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>该命令立即生效;
参数配置自动保存。</td></tr><tr><td>参考
3GPP TS 27.007</td><td></td></tr></table>

# 参数

<table><tr><td>&lt;service&gt;</td><td>整型。使用的服务或优选服务。</td></tr><tr><td></td><td>0 GPRS</td></tr><tr><td></td><td>1 电路交互数据格式</td></tr><tr><td></td><td>2 优选GPRS（GPRS不可用时使用电路交互数据格式）</td></tr><tr><td></td><td>3 优选电路交互数据格式（电路交互数据格式不可用时使用分组域）</td></tr><tr><td>&lt;err&gt;</td><td>错误码。参考第12.5章。</td></tr></table>

# 备注

部分软件版本不支持该命令，详情请咨询移远通信技术支持。

# 10.14. AT+CEREG EPS 网络注册状态

该命令用于查询网络注册状态并控制网络注册状态的非请求结果码的上报。

⚫ <n>=1 时，控制 URC +CEREG: <stat>的上报，该 URC 表示 E-UTRAN 中 MT 的 EPS 网络注册状态的变化。

<n>=2 时，控制 URC +CEREG: <stat>[,<tac>,<ci>[,<AcT>]]的上报，该 URC 表示 E-UTRAN中的网络小区的变化。

<table><tr><td colspan="2">AT+CEREG EPS 网络注册状态</td></tr><tr><td rowspan="2">测试命令
AT+CEREG=?</td><td>响应
+CEREG: (支持的&lt;n&gt;列表)</td></tr><tr><td>OK</td></tr><tr><td rowspan="2">查询命令
AT+CEREG?</td><td>响应
+CEREG: &lt;n&gt;,&lt;stat&gt;[,&lt;tac&gt;,&lt;ci&gt;[,&lt;AcT&gt;]]</td></tr><tr><td>OK</td></tr><tr><td rowspan="2">设置命令
AT+CEREG[=&lt;n&gt;]</td><td>响应
OK</td></tr><tr><td>或者
ERROR</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>该命令立即生效;
执行 AT&amp;W 后将保存参数配置。</td></tr><tr><td>参考
3GPP TS 27.007</td><td></td></tr></table>

# 参数

```txt
整型。控制非请求结果码的显示。0 禁止上报网络注册 URC1 允许上报网络注册 URC+CEREG: <stat>2 允许上报网络注册和位置信息 URC+CEREG:[,<tac>,<ci>[,<AcT>]整型。EPS注册状态。0 未注册。MT当前未搜索到待注册的运营商。1 已注册，归属地网络。2 未注册，但MT当前正尝试附着或搜索网络以进行注册。3 注册被拒绝。4 未知。5 已注册，漫游状态。字符串类型。十六进制格式的两字节位置区号。字符串类型。十六进制格式的28字节（E-UTRAN）小区ID。整型。注册网络的接入技术。0 GSM2 UTRAN3 GSM W/EGPRS4 UTRAN W/HSDPA5 UTRAN W/HSUPA6 UTRAN W/HSDPA and HSUPA7 E-UTRAN
```

# 10.15. AT+QGDCNT 流量统计

该命令用于查询模块发送或接收的字节数。


AT+QGDCNT 流量统计


<table><tr><td>测试命令
AT+QGDCNT=?</td><td>响应
+QGDCNT: (支持的&lt;op&gt;列表)
OK</td></tr><tr><td>查询命令
AT+QGDCNT?</td><td>响应
+QGDCNT: &lt;bytes_sent&gt;,&lt;bytes_recv&gt;OK</td></tr><tr><td>设置命令
AT+QGDCNT=&lt;op&gt;</td><td>响应
OK
或者
ERROR</td></tr><tr><td></td><td>若错误与ME相关:
+CME ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>-</td></tr></table>

# 参数

```txt
<op> 整型。数据操作类型。0 重置数据1 保存数据结果到NV，若需要自动保存结果，请参考AT+QAUGDCNT。<bytes_sent> 整型。发送流量大小。<bytes_recv> 整型。接收流量大小。<err> 错误码。参考第12.5章。
```

# 备注

```txt
模块开机后从NV中的数据计数器结果中加载<bytes_sent>和<bytes_recv>。NV中的默认结果为0。
```

# 举例

```txt
AT+QGDCNT=? //测试命令  
+QGDCNT: (0,1)  
OK  
AT+QGDCNT? //查询发送或接收的字节数  
+QGDCNT: 3832,4618  
OK  
AT+QGDCNT=1 //保存结果至NV  
OK  
AT+QGDCNT=0 //重启数据计数器  
OK
```

# 10.16. AT+QAUGDCNT 自动保存流量统计

该命令允许 AT+QGDCNT 自动将流量统计结果保存至 NV。


AT+QAUGDCNT 自动保存流量统计


<table><tr><td>测试命令
AT+QAUGDCNT=?</td><td>响应
+QAUGDCNT: (支持的&lt;value&gt;列表)
OK</td></tr><tr><td>查询命令
AT+QAUGDCNT?</td><td>响应
+QAUGDCNT: &lt;value&gt;
OK</td></tr><tr><td>设置命令
AT+QAUGDCNT=&lt;value&gt;</td><td>响应
OK
或者
ERROR
若错误与ME相关:
+CME ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>该命令立即生效;
参数配置不保存。</td></tr></table>

# 参数

```txt
整型。AT+QGDCNT自动将结果保存至NV的时间间隔。范围：0、30~65535；默认值：0；单位：秒。若设置为0，则禁用自动保存功能。错误码。参考第12.5章。
```

# 举例

```txt
AT+QAUGDCNT=? //测试命令  
+QAUGDCNT: (0,30-65535)  
OK  
AT+QAUGDCNT=35 //设置 AT+QGDCNT 自动保存流量统计结果的时间间隔为 35 秒 OK  
AT+QAUGDCNT? //查询自动保存的时间间隔  
+QAUGDCNT: 35
```

OK 

# 10.17. AT+QNETDEVCTL 连接 USB 网卡

该命令用于连接 USB 网卡进行网卡拨号。

<table><tr><td colspan="2">AT+QNETDEVCTL 连接 USB 网卡</td></tr><tr><td>测试命令
AT+QNETDEVCTL=?</td><td>响应
+QNETDEVCTL: (支持的(type)列表), (支持的CID)列表), (支持的&lt;URC_en&gt;列表)
OK</td></tr><tr><td>查询命令
AT+QNETDEVCTL?</td><td>响应
+QNETDEVCTL: &lt;type&gt;,&lt;cid&gt;,&lt;URC_en&gt;,&lt;state&gt;
OK</td></tr><tr><td>设置命令
AT+QNETDEVCTL=&lt;type&gt;,&lt;cid&gt;[,&lt;URC_en&gt;]</td><td>响应
OK
或者
ERROR
若错误与ME相关:
+CME ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>2秒</td></tr><tr><td>特性说明</td><td>该命令立即生效。
当(type)=3时,参数配置自动保存。</td></tr></table>

# 参数

<table><tr><td>&lt;type&gt;</td><td>整型。操作类型。</td></tr><tr><td></td><td>0 断开网卡连接</td></tr><tr><td></td><td>1 仅连接网卡一次</td></tr><tr><td></td><td>3 自动连接网卡</td></tr><tr><td>&lt;cid&gt;</td><td>整型。PDP的上下文。范围：1~15。该参数指定一个目标PDP上下文，用于其他和PDP上下文相关的命令中。</td></tr><tr><td>&lt;URC_en&gt;</td><td>整型。是否开启URC+QNETDEVSTATUS: &lt;status&gt;上报。</td></tr><tr><td></td><td>0 关闭</td></tr><tr><td></td><td>1 开启</td></tr><tr><td>&lt;status&gt;</td><td>整型。网卡连接状态。</td></tr><tr><td></td><td>0 网卡与网络断开连接</td></tr><tr><td rowspan="4">&lt;state&gt;</td><td>1 网卡与网络连接成功</td></tr><tr><td>整型。网络连接状态</td></tr><tr><td>0 未连接</td></tr><tr><td>1 已连接</td></tr><tr><td>&lt;err&gt;</td><td>错误码。参考第12.5章。</td></tr></table>

# 举例

```txt
AT+QNETDEVCTL?  
+QNETDEVCTL: (0,1,3), (1-15), (0,1)  
OK  
AT+QNETDEVCTL=1,1,1 //设置网卡拨号方式为手动连接，使用第一路PDP，开启URC上报  
OK  
AT+QNETDEVCTL? //查询USB网卡状态  
+QNETDEVCTL: 1,1,1,1  
OK
```

# 10.18. AT+QCEERCATCFG 配置 2G/4G 下 AT+CEER 返回格式

该命令用于配置2G/4G下AT+CEER返回格式。

<table><tr><td colspan="2">AT+QCEERCATCFG 配置2G/4G下AT+CEER返回格式</td></tr><tr><td>测试命令
AT+QCEERCATCFG=?</td><td>响应
+QCEERCATCFG: (支持的&lt;mode&gt;列表)
OK</td></tr><tr><td>设置命令
AT+QCEERCATCFG=&lt;mode&gt;</td><td>响应
OK
或者
ERROR
若出现任何错误与ME功能相关:
+CME ERROR: &lt;err&gt;</td></tr><tr><td>查询命令
AT+QCEERCATCFG?</td><td>响应
+QCEERCATCFG: &lt;mode&gt;OK</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr></table>

特性说明

该命令立即生效；参数配置自动保存。

# 参数

<table><tr><td>&lt;mode&gt;</td><td>整型。AT+CEER返回格式。</td></tr><tr><td></td><td>0 AT+CEER返回格式为+CEER: &lt;text&gt;</td></tr><tr><td></td><td>1 AT+CEER返回格式为+CEER: &lt;category&gt;,&lt;cause&gt;,&lt;description&gt;</td></tr><tr><td>&lt;text&gt;</td><td>字符串类型。网络拒绝值的错误码编号和错误内容。例如：&quot;15 No Suitable Cells In Tracking Area&quot;。</td></tr><tr><td>&lt;category&gt;</td><td>字符串类型。网络拒绝的策略。例如：若是注册过程中被拒，提示&quot;EMM attach error&quot;。</td></tr><tr><td>&lt;cause&gt;</td><td>整型。网络拒绝的错误码，例如：15。</td></tr><tr><td>&lt;description&gt;</td><td>字符串类型。网络拒绝的错误原因，是针对&lt;cause&gt;的说明。</td></tr><tr><td>&lt;err&gt;</td><td>错误码。参考第12.5章。</td></tr></table>

# 备注

部分软件版本不支持该命令，详情请咨询移远技术支持。

# 举例

```txt
AT+QCEERCATCFG=0   
OK   
AT+CFUN=0   
OK   
AT+CFUN=1   
OK   
AT+CEER   
+CEER:"15 No Suitable Cells In tracking Area"   
OK   
AT+QCEERCATCFG=1   
OK   
AT+CFUN=0   
OK   
AT+CFUN=1   
OK   
AT+CEER   
+CEER:"EMM attach error",15,"No Suitable Cells In tracking Area #15"" OK 
```

# 11 硬件相关命令

# 11.1. AT+QPOWD 关闭模块

该命令用于关闭模块。命令执行成功后立即返回 OK，随后 UE 注销网络。注销完成后 UE 输出POWERED DOWN 并进入关机状态。注销网络最大时长为 60 秒。为避免数据丢失，在输出 POWEREDDOWN 或拉低模块STATUS 引脚之前，不能断开UE 电源。

<table><tr><td colspan="2">AT+QPOWD 关闭模块</td></tr><tr><td rowspan="2">测试命令
AT+QPOWD=?</td><td>响应
+QPOWD: (支持的&lt;n&gt;列表)</td></tr><tr><td>OK</td></tr><tr><td rowspan="2">设置命令
AT+QPOWD[=&lt;n&gt;]</td><td>响应
OK</td></tr><tr><td>POWERED DOWN</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>-</td></tr></table>

# 参数

<table><tr><td colspan="2">整型。模块关机。</td></tr><tr><td>0</td><td>立即关机</td></tr><tr><td>1</td><td>正常关机</td></tr></table>

# 11.2. AT+CCLK 实时时钟

该命令用于设置和查询模块实时时钟（RTC）。模块保留当前设置，直至模块完全关机。

<table><tr><td colspan="2">AT+CCLK 实时时钟</td></tr><tr><td>测试命令</td><td>响应</td></tr><tr><td>AT+CCLK=?</td><td>OK</td></tr><tr><td>查询命令</td><td>响应</td></tr><tr><td>AT+CCLK?</td><td>+CCLK: &lt;time&gt;</td></tr><tr><td></td><td>OK</td></tr><tr><td>设置命令</td><td>响应</td></tr><tr><td>AT+CCLK=&lt;time&gt;</td><td>OK</td></tr><tr><td></td><td>若错误与ME功能相关:</td></tr><tr><td></td><td>+CME ERROR: &lt;err&gt;</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>该命令立即生效;</td></tr><tr><td></td><td>重启后参数配置不保存。</td></tr><tr><td>参考</td><td></td></tr><tr><td>3GPP TS 27.007</td><td></td></tr></table>

# 参数

<table><tr><td>&lt;time&gt;</td><td>字符串类型。格式：&quot;yy/MM/dd,hh:mm:ss±zz&quot;,分别表示年(最后两位)、月、日、小时、分
钟、秒和时区(以15分钟为单位显示本地时间和GMT时间的差异;范围:-48~+56)。例如:
1994年5月6日22:10:00 GMT + 2小时等于“94/05/06,22:10:00+08”。</td></tr><tr><td>&lt;err&gt;</td><td>错误码。参考第12.5章。</td></tr></table>

# 举例

<table><tr><td>AT+CCLK?</td><td>//查询本地时间。</td></tr><tr><td>+CCLK: &quot;08/01/04,00:19:43+00&quot;</td><td></td></tr><tr><td>OK</td><td></td></tr></table>

# 11.3. AT+QSCLK 禁用/启用睡眠模式

该命令用于控制模块是否进入睡眠模式。若设置<n>=1，DTR 和WAKEUP_IN 引脚均被拉高时，模块将直接进入睡眠模式。若 DTR 和 WAKEUP_IN 引脚均被拉低，模块无法进入睡眠模式，仅当 DTR 和WAKEUP_IN 引脚均被拉高时，模块方可进入睡眠模式。

# AT+QSCLK 禁用/启用睡眠模式

<table><tr><td>测试命令
AT+QSCLK=?</td><td>响应
+QSCLK: (支持的&lt;n&gt;列表)
OK</td></tr><tr><td>查询命令
AT+QSCLK?</td><td>响应
+QSCLK: &lt;n&gt;
OK</td></tr><tr><td>设置命令
AT+QSCLK=&lt;n&gt;</td><td>响应
OK</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>该命令立即生效;
参数配置不保存。</td></tr><tr><td>参考
Quectel</td><td></td></tr></table>

# 参数

<n> 整型。禁用或启用睡眠模式。

0 禁用

1 启用。由 DTR 和 WAKEUP_IN 控制

# 11.4. AT+CBC 查询/读取电池充电信息

该命令用于查询或读取电池的充电状态信息。

# AT+CBC 查询/读取电池充电信息

测试命令

AT+CBC=? 

响应

+CBC: (支持的<bcs>列表),(支持的<bcl>列表),<voltage>

OK 

<table><tr><td>执行命令
AT+CBC</td><td>响应
+CBC: &lt;bcs&gt;,&lt;bcl&gt;,&lt;voltage&gt;OK</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>该命令立即生效;
参数配置不保存。</td></tr></table>

# 参数

<table><tr><td>&lt;bs&gt;</td><td>整型。电池充电状态。</td></tr><tr><td></td><td>0   未充电</td></tr><tr><td></td><td>1   正在充电</td></tr><tr><td></td><td>2   充电已完成</td></tr><tr><td>&lt;bcl&gt;</td><td>整型。电池电量。</td></tr><tr><td></td><td>0~100 电池剩余的百分比电量</td></tr><tr><td>&lt;voltage&gt;</td><td>整型。电池电压。单位：mV。</td></tr></table>

# 举例

<table><tr><td>AT+CBC
+CBC: 0,0,3899</td><td>//读取模块当前电池电压为3899mV</td></tr><tr><td>OK</td><td></td></tr></table>

# 备注

1. 部分软件版本不支持该命令。有关模块支持情况的详细信息，请联系移远通信技术支持。

2. 命令执行后，读取结果可能同实际值的误差较大。

# 11.5. AT+QADC 读取 ADC 值

该命令用于读取ADC 通道的电压值。

<table><tr><td colspan="2">AT+QADC 读取 ADC 值</td></tr><tr><td>测试命令
AT+QADC=?</td><td>响应
+QADC: (支持的&lt;port&gt;列表)
OK</td></tr><tr><td>设置命令
AT+QADC=&lt;port&gt;</td><td>响应
+QADC: &lt;status&gt;,&lt;value&gt;OK</td></tr><tr><td>最大响应时间</td><td>300毫秒</td></tr><tr><td>特性说明</td><td>-</td></tr></table>

# 参数

<table><tr><td>&lt;port&gt;</td><td>整型。ADC的通道号。</td></tr><tr><td></td><td>0 ADC通道0</td></tr><tr><td></td><td>1 ADC通道1</td></tr><tr><td>&lt;status&gt;</td><td>整型。是否成功读取ADC值。</td></tr><tr><td></td><td>0 失败</td></tr><tr><td></td><td>1 成功</td></tr><tr><td>&lt;value&gt;</td><td>整型。指定ADC通道的电压。单位：mV。</td></tr></table>

# 备注

1. 部分软件版本不支持该命令。有关模块支持情况的详细信息，请联系移远通信技术支持。

2. 命令执行后，读取结果可能同实际值的误差较大。

# 12 附录

# 12.1. 术语缩写


表 6：术语缩写


<table><tr><td>缩写</td><td>英文全称</td><td>中文全称</td></tr><tr><td>3GPP</td><td>3rd Generation Partnership Project</td><td>第三代合作伙伴计划</td></tr><tr><td>ACK</td><td>Acknowledgement</td><td>确认消息</td></tr><tr><td>AMR</td><td>Adaptive Multi-Rate</td><td>自适应多速率</td></tr><tr><td>APN</td><td>Access Point Name</td><td>接入点名称</td></tr><tr><td>ASCII</td><td>American Standard Code for Information Interchange</td><td>美国信息交换标准码</td></tr><tr><td>BAIC</td><td>Bar All Incoming Calls</td><td>禁止所有来电</td></tr><tr><td>BAOC</td><td>Bar All Outgoing Calls</td><td>禁止所有呼出</td></tr><tr><td>BCD</td><td>Binary-Coded Decimal</td><td>二进制编码的十进数</td></tr><tr><td>BIC Roam</td><td>Bar Incoming Calls when Roaming outside the home country</td><td>在归属地以外漫游时禁止所有来电</td></tr><tr><td>BIP</td><td>Bearer Independent Protocol</td><td>承载独立协议</td></tr><tr><td>BOIC</td><td>Bar Outgoing International Calls</td><td>禁止所有国际呼出</td></tr><tr><td>BOIC-exHC</td><td>Bar Outgoing International Calls except to Home Country</td><td>禁止除归属地国家外的国际呼出</td></tr><tr><td>CBM</td><td>Cell Broadcast Message</td><td>小区广播消息</td></tr><tr><td>CBS</td><td>Cell Broadcast Service</td><td>小区广播服务</td></tr><tr><td>COL</td><td>Connected Line</td><td>被叫线路</td></tr><tr><td>CS</td><td>Circuit Switched/Circuit Switching</td><td>电路交换</td></tr><tr><td>CSD</td><td>Circuit Switched Data</td><td>电路交换数据</td></tr><tr><td>CUG</td><td>Closed User Group</td><td>闭合用户群</td></tr><tr><td>DCD</td><td>Data Carrier Detection</td><td>数据载波检测</td></tr><tr><td>DCE</td><td>Data Circuit-terminating Equipment</td><td>数据电路终端设备</td></tr><tr><td>DCS</td><td>Data Coding Scheme</td><td>数据编码方案</td></tr><tr><td>DHCP</td><td>Dynamic Host Configuration Protocol</td><td>动态主机设置协议</td></tr><tr><td>DTE</td><td>Data Terminal Equipment</td><td>数据终端设备</td></tr><tr><td>DTR</td><td>Data Terminal Ready</td><td>数据终端就绪</td></tr><tr><td>ECT</td><td>Explicit Call Transfer</td><td>呼叫转接</td></tr><tr><td>EDGE</td><td>Enhanced Data Rates for GSM Evolution</td><td>增强型数据速率 GSM 演进技术</td></tr><tr><td>EGPRS</td><td>Enhanced General Packet Radio Service</td><td>增强型数据速率 GSM 演进技术</td></tr><tr><td>EPS</td><td>Evolved Packet System</td><td>演进型分组系统</td></tr><tr><td>ESM</td><td>EPS Session Management</td><td>EPS 会话管理</td></tr><tr><td>E-UTRAN</td><td>Evolved Universal Terrestrial Radio Access Network</td><td>演进型通用陆地无线接入网</td></tr><tr><td>FDD</td><td>Frequency Division Duplex</td><td>频分双工</td></tr><tr><td>GGSN</td><td>Gateway GPRS Support Node</td><td>网关 GPRS 支持节点</td></tr><tr><td>GMM</td><td>GPRS Mobility Management</td><td>GPRS 移动性管理</td></tr><tr><td>GMT</td><td>Greenwich Mean Time</td><td>格林威治时间</td></tr><tr><td>GPIO</td><td>General-Purpose Input/Output</td><td>通用型输入/输出</td></tr><tr><td>GPRS</td><td>General Packet Radio Service</td><td>通用分组无线业务</td></tr><tr><td>GSM</td><td>Global System for Mobile Communications</td><td>全球移动通信系统</td></tr><tr><td>HLR</td><td>Home Location Register</td><td>归属位置寄存器</td></tr><tr><td>HSDPA</td><td>High Speed Downlink Packet Access</td><td>高速下行分组接入</td></tr><tr><td>HSPA+</td><td>High Speed Packet Access</td><td>增强高速分组接入</td></tr><tr><td>HSUPA</td><td>High Speed Uplink Packet Access</td><td>高速上行分组接入</td></tr><tr><td>ICCID</td><td>Integrated Circuit Card Identifier</td><td>集成电路卡识别码</td></tr><tr><td>IMEI</td><td>International Mobile Equipment Identity</td><td>国际移动设备识别码</td></tr><tr><td>IMS</td><td>IP Multimedia Subsystem</td><td>IP 多媒体子系统</td></tr><tr><td>IMSI</td><td>International Mobile Subscriber Identity</td><td>国际移动用户识别码</td></tr><tr><td>IP</td><td>Internet Protocol</td><td>互联网协议</td></tr><tr><td>IPv4</td><td>Internet Protocol version 4</td><td>第 4 版互联网协议</td></tr><tr><td>IPv6</td><td>Internet Protocol version 6</td><td>第 6 版互联网协议</td></tr><tr><td>IRA</td><td>International Reference Alphabet (7-bit coded character set)</td><td>7-bit 国际参考字母编码字符集</td></tr><tr><td>LLC</td><td>Logical Link Control</td><td>逻辑链路控制</td></tr><tr><td>LTE</td><td>Long-Term Evolution</td><td>长期演进</td></tr><tr><td>ME</td><td>Mobile Equipment</td><td>移动设备</td></tr><tr><td>MO</td><td>Mobile Original</td><td>移动主叫</td></tr><tr><td>MS</td><td>Mobile Station</td><td>移动台</td></tr><tr><td>MSISDN</td><td>Mobile Subscriber International Integrated Service Digital Network number</td><td>移动台国际用户识别码</td></tr><tr><td>MT</td><td>Mobile Terminal</td><td>移动终端</td></tr><tr><td>NAS</td><td>Non-Access Stratum</td><td>非接入层</td></tr><tr><td>NIC</td><td>Network Interface Controller</td><td>网络接口控制器</td></tr><tr><td>NITZ</td><td>Network Identity and Time Zone / Network Informed Time Zone</td><td>网络标识和时区</td></tr><tr><td>NSAPI</td><td>Network Service Access Point Identifier</td><td>网络服务接入点标识符</td></tr><tr><td>NV</td><td>Non-Volatile Random Access Memory</td><td>非易失性存储器</td></tr><tr><td>P-CSCF</td><td>Proxy-Call Session Control Function</td><td>代理呼叫会话控制功能</td></tr><tr><td>PDN</td><td>Public Data Network</td><td>公用数据网络</td></tr><tr><td>PDP</td><td>Packet Data Protocol</td><td>分组数据协议</td></tr><tr><td>PDU</td><td>Protocol Data Unit</td><td>协议数据单元</td></tr><tr><td>PIN</td><td>Personal Identification Number</td><td>个人识别号</td></tr><tr><td>PLMN</td><td>Public Land Mobile Network</td><td>公共陆地移动网络</td></tr><tr><td>PPP</td><td>Point-to-Point Protocol</td><td>点到点协议</td></tr><tr><td>PS</td><td>Packet Switch</td><td>分组交换</td></tr><tr><td>PSC</td><td>Primary Synchronization Code</td><td>基本同步码</td></tr><tr><td>PUK</td><td>PIN Unlock Key</td><td>个人识别密码解锁码</td></tr><tr><td>RDI</td><td>Remote Defect Indication</td><td>远端缺陷指示</td></tr><tr><td>RF</td><td>Radio Frequency</td><td>射频</td></tr><tr><td>RI</td><td>Ring Indicator</td><td>振铃指示</td></tr><tr><td>RRC</td><td>Radio Resource Control</td><td>无线资源控制</td></tr><tr><td>RSCP</td><td>Received Signal Code Power</td><td>接收信号码功率</td></tr><tr><td>RTC</td><td>Real-Time Clock</td><td>实时时钟</td></tr><tr><td>RTS/CTS</td><td>Request To Send/Clear To Send</td><td>请求/清除发送</td></tr><tr><td>RxQual</td><td>Receive Quality</td><td>接收质量</td></tr><tr><td>SAP</td><td>Service Access Point</td><td>服务访问点</td></tr><tr><td>SDU</td><td>Service Data Unit</td><td>服务数据单元</td></tr><tr><td>SMS</td><td>Short Messaging Service</td><td>短消息业务</td></tr><tr><td>SMSC</td><td>Short Message Service Center</td><td>短消息服务中心</td></tr><tr><td>SNDCP</td><td>SubNetwork Dependence Convergence Protocol</td><td>子网相关汇聚协议</td></tr><tr><td>TA</td><td>Terminal Adapter</td><td>终端适配器</td></tr><tr><td>TCP</td><td>Transmission Control Protocol</td><td>传输控制协议</td></tr><tr><td>TDD</td><td>Time Division Duplex</td><td>时分双工</td></tr><tr><td>TE</td><td>Terminal Equipment</td><td>终端设备</td></tr><tr><td>TFT</td><td>Traffic Flow Template</td><td>业务流模板</td></tr><tr><td>UART</td><td>Universal Asynchronous Receiver/Transmitter</td><td>通用异步收发传输器</td></tr><tr><td>UCS2</td><td>Universal Character Set (UCS-2) Format</td><td>通用字符集格式</td></tr><tr><td>UDH</td><td>User Data Header</td><td>用户数据头</td></tr><tr><td>UDP</td><td>User Datagram Protocol</td><td>用户数据报协议</td></tr><tr><td>UE</td><td>User Equipment</td><td>用户设备</td></tr><tr><td>UICC</td><td>Universal Integrated Circuit Card</td><td>通用集成电路卡</td></tr><tr><td>UIM</td><td>User Identity Module</td><td>用户识别模块</td></tr><tr><td>UMTS</td><td>Universal Mobile Telecommunications System</td><td>通用移动通信系统</td></tr><tr><td>URC</td><td>Unsolicited Result Code</td><td>非请求结果码</td></tr><tr><td>USB</td><td>Universal Serial Bus</td><td>通用串行总线</td></tr><tr><td>(U)SIM</td><td>(Universal) Subscriber Identity Module</td><td>（通用）用户识别模块</td></tr><tr><td>UTRAN</td><td>Universal Terrestrial Radio Access Network</td><td>通用陆地无线接入网</td></tr><tr><td>VBAT</td><td>Voltage at Battery (Pin)</td><td>电池电压（引脚）</td></tr><tr><td>VLR</td><td>Visitor Location Register</td><td>拜访位置寄存器</td></tr><tr><td>WCDMA</td><td>Wideband Code Division Multiple Access</td><td>宽带码分多址</td></tr></table>

# 12.2. AT&F 影响到的 AT 命令及参数


表 7：AT&F影响到的AT命令及参数


<table><tr><td>AT命令</td><td>参数名称</td><td>默认值</td></tr><tr><td>ATE</td><td></td><td>1</td></tr><tr><td>ATQ</td><td></td><td>0</td></tr><tr><td>ATS0</td><td></td><td>0</td></tr><tr><td>ATS3</td><td></td><td>13</td></tr><tr><td>ATS4</td><td></td><td>10</td></tr><tr><td>ATS5</td><td></td><td>8</td></tr><tr><td>ATV</td><td></td><td>1</td></tr><tr><td>ATX</td><td>&lt;value&gt;</td><td>4</td></tr><tr><td>AT&amp;C</td><td>&lt;value&gt;</td><td>1</td></tr><tr><td>AT&amp;D</td><td>&lt;value&gt;</td><td>2</td></tr><tr><td>AT+IFC</td><td>&lt;dce_by_dte&gt;,&lt;dte_by_dce&gt;</td><td>0,0</td></tr><tr><td>AT+CREG</td><td>&lt;n&gt;</td><td>0</td></tr><tr><td>AT+CGREG</td><td>&lt;n&gt;</td><td>0</td></tr><tr><td>AT+CMEE</td><td>&lt;n&gt;</td><td>1</td></tr><tr><td>AT+CSCS</td><td>&lt;chset&gt;</td><td>"GSM"</td></tr><tr><td>AT+CSMS</td><td>service&gt;</td><td>0</td></tr><tr><td>AT+CMGF</td><td>&lt;mode&gt;</td><td>0</td></tr><tr><td>AT+CSMP</td><td>&lt;fo&gt;,&lt;vp&gt;,&lt;pid&gt;,&lt;dcs&gt;</td><td>17,167,0,0</td></tr><tr><td>AT+CSDH</td><td>&lt;show&gt;</td><td>0</td></tr><tr><td>AT+CSCB</td><td>&lt;mode&gt;</td><td>0</td></tr><tr><td>AT+CPMS</td><td>&lt;mem1&gt;,&lt;mem2&gt;,&lt;mem3&gt;</td><td>"ME","ME","ME"</td></tr><tr><td>AT+CNMI</td><td>&lt;mode&gt;,&lt;mt&gt;,&lt;bm&gt;,&lt;ds&gt;,&lt;bfr&gt;</td><td>2,1,0,0,0</td></tr><tr><td>AT+CMMS</td><td>&lt;n&gt;</td><td>0</td></tr><tr><td>AT+COLP</td><td>&lt;n&gt;</td><td>0</td></tr><tr><td>AT+CTZR</td><td>&lt;reporting&gt;</td><td>0</td></tr><tr><td>AT+CPBS</td><td>&lt;storage&gt;</td><td>SM</td></tr><tr><td>AT+CGEREP</td><td>&lt;mode&gt;,&lt;brf&gt;</td><td>0,0</td></tr><tr><td>AT+CEREG</td><td>&lt;n&gt;</td><td>0</td></tr></table>

# 12.3. AT&W 影响到的 AT 命令及参数


表 8：AT&W 影响到的 AT 命令及参数


<table><tr><td>AT命令</td><td>参数名称</td><td>是否通过AT&amp;V显示</td></tr><tr><td>ATE</td><td></td><td>是</td></tr><tr><td>ATQ</td><td></td><td>是</td></tr><tr><td>ATS0</td><td></td><td>是</td></tr><tr><td>ATV</td><td></td><td>是</td></tr><tr><td>ATX</td><td></td><td>是</td></tr><tr><td>AT&amp;C</td><td></td><td>是</td></tr><tr><td>AT&amp;D</td><td></td><td>是</td></tr><tr><td>AT+IFC</td><td></td><td>否</td></tr><tr><td>AT+IPR</td><td></td><td>否</td></tr><tr><td>AT+CREG</td><td></td><td>否</td></tr><tr><td>AT+CGREG</td><td></td><td>否</td></tr><tr><td>AT+CEREG</td><td></td><td>否</td></tr></table>

# 12.4. ATZ 影响到的 AT 命令及参数


表 9：ATZ影响到的AT命令及参数


<table><tr><td>AT命令</td><td>参数名称</td><td>默认值</td></tr><tr><td>ATE</td><td></td><td>1</td></tr><tr><td>ATQ</td><td></td><td>0</td></tr><tr><td>ATS0</td><td></td><td>0</td></tr><tr><td>ATV</td><td>&lt;value&gt;</td><td>1</td></tr><tr><td>ATX</td><td>&lt;value&gt;</td><td>4</td></tr><tr><td>AT&amp;C</td><td>&lt;value&gt;</td><td>1</td></tr><tr><td>AT&amp;D</td><td>&lt;value&gt;</td><td>2</td></tr><tr><td>AT+IFC</td><td>&lt;dce_by_dte&gt;,&lt;dte_by_dce&gt;</td><td>0,0</td></tr><tr><td>AT+CREG</td><td>&lt;n&gt;</td><td>0</td></tr><tr><td>AT+CGREG</td><td>&lt;n&gt;</td><td>0</td></tr><tr><td>AT+CEREG</td><td>&lt;n&gt;</td><td>0</td></tr></table>

# 12.5. CME ERROR 错误码汇总

最终结果码+CME ERROR: <err>表示和移动设备或者网络相关的错误。操作类似于 ERROR 结果码。如果同一命令行中任一命令上报+CME ERROR: <err>，则该命令行中上报+CME ERROR: <err>的命令之后的命令将不会被执行，而该命令之前已被执行的命令则不会返回ERROR 或OK结果码。上报的<err>可以为数值型也可以为字符型，具体的上报形式可以通过 AT+CMEE来设置。

<err>值常用于普通消息命令。下表列举了部分通用或GPRS相关ERROR码，此表不包含GSM规范中描述的 GSM协议错误相关错误码。


表 10：+CME ERROR: <err>错误码描述


<table><tr><td>数值型&lt;err&gt;</td><td>字符型&lt;err&gt;</td><td>中文含义</td></tr><tr><td>0</td><td>phone failure</td><td>拨打电话失败</td></tr><tr><td>1</td><td>no connection to phone</td><td>电话未连接</td></tr><tr><td>2</td><td>phone-adaptor link reserved</td><td>保留电话适配器连接</td></tr><tr><td>3</td><td>operation not allowed</td><td>操作不允许</td></tr><tr><td>4</td><td>operation not supported</td><td>操作不支持</td></tr><tr><td>5</td><td>PH-SIM PIN required</td><td>需要PH-SIM卡PIN码</td></tr><tr><td>6</td><td>PH-FSIM PIN required</td><td>需要PH-FSIM卡PIN码</td></tr><tr><td>7</td><td>PH-FSIM PUK required</td><td>需要 PH-FSIM 卡 PUK 码</td></tr><tr><td>10</td><td>SIM not inserted</td><td>未插入 SIM 卡</td></tr><tr><td>11</td><td>SIM PIN required</td><td>需要 SIM 卡 PIN 码</td></tr><tr><td>12</td><td>SIM PUK required</td><td>需要 SIM 卡 PUK 码</td></tr><tr><td>13</td><td>SIM failure</td><td>SIM 卡失败</td></tr><tr><td>14</td><td>SIM busy</td><td>SIM 卡忙</td></tr><tr><td>15</td><td>SIM wrong</td><td>SIM 卡错误</td></tr><tr><td>16</td><td>incorrect password</td><td>密码不正确</td></tr><tr><td>17</td><td>SIM PIN2 required</td><td>需要 SIM 卡 PIN2 码</td></tr><tr><td>18</td><td>SIM PUK2 required</td><td>需要 SIM 卡 PUK2 码</td></tr><tr><td>20</td><td>memory full</td><td>内存已满</td></tr><tr><td>21</td><td>invalid index</td><td>无效索引</td></tr><tr><td>22</td><td>not found</td><td>未发现</td></tr><tr><td>23</td><td>memory failure</td><td>内存不足</td></tr><tr><td>24</td><td>text string too long</td><td>文本字符过长</td></tr><tr><td>25</td><td>invalid characters in text string</td><td>无效文本字符</td></tr><tr><td>26</td><td>dial string too long</td><td>拨号字符过长</td></tr><tr><td>27</td><td>invalid characters in dial string</td><td>无效拨号字符</td></tr><tr><td>30</td><td>no network service</td><td>无网络服务</td></tr><tr><td>31</td><td>network timeout</td><td>网络超时</td></tr><tr><td>32</td><td>network not allowed - emergency calls only</td><td>网络不允许-仅支持紧急通话</td></tr><tr><td>40</td><td>network personalization PIN required</td><td>需要网络个性化 PIN 码</td></tr><tr><td>41</td><td>network personalization PUK required</td><td>需要网络个性化 PUK 码</td></tr><tr><td>42</td><td>network subset personalization PIN required</td><td>需要网络子集个性化 PIN 码</td></tr><tr><td>43</td><td>network subset personalization PUK required</td><td>需要网络子集个性化 PUK 码</td></tr><tr><td>44</td><td>service provider personalization PIN required</td><td>需要网络服务商个性化 PIN 码</td></tr><tr><td>45</td><td>service provider personalization PUK required</td><td>需要网络服务商个性化 PUK 码</td></tr><tr><td>46</td><td>corporate personalization PIN required</td><td>需要企业个性化 PIN 码</td></tr><tr><td>47</td><td>corporate personalization PUK required</td><td>需要企业个性化 PUK 码</td></tr><tr><td>901</td><td>audio unknown error</td><td>音频未知错误</td></tr><tr><td>902</td><td>audio invalid parameters</td><td>音频无效参数</td></tr><tr><td>903</td><td>audio operation not supported</td><td>音频操作不支持</td></tr><tr><td>904</td><td>audio device busy</td><td>音频设备忙</td></tr></table>

# 12.6. CMS ERROR 错误码汇总

最终结果码+CMS ERROR: <err>表示和移动设备或者网络相关的错误。操作类似于 ERROR 结果码，同一命令行中未执行任一命令，则不会返回ERROR 或 OK结果码。<err>值常用于普通消息命令。

<err>值常用于普通消息命令。


表 11：+CMS ERROR: <err>错误码描述


<table><tr><td>数值型&lt;err&gt;</td><td>字符型&lt;err&gt;</td><td>中文含义</td></tr><tr><td>300</td><td>ME failure</td><td>ME 失败</td></tr><tr><td>301</td><td>SMS ME reserved</td><td>保留 SMS ME</td></tr><tr><td>302</td><td>operation not allowed</td><td>操作不允许</td></tr><tr><td>303</td><td>operation not supported</td><td>操作不支持</td></tr><tr><td>304</td><td>invalid PDU mode</td><td>无效 PDU 模式</td></tr><tr><td>305</td><td>invalid text mode</td><td>无效文本模式</td></tr><tr><td>310</td><td>(U)SIM not inserted</td><td>未插入(U)SIM 卡</td></tr><tr><td>311</td><td>(U)SIM PIN required</td><td>需要(U)SIM 卡 PIN 码</td></tr><tr><td>312</td><td>PH-(U)SIM PIN required</td><td>需要 PH-(U)SIM 卡 PIN 码</td></tr><tr><td>313</td><td>(U)SIM failure</td><td>(U)SIM卡失败</td></tr><tr><td>314</td><td>(U)SIM busy</td><td>(U)SIM卡忙</td></tr><tr><td>315</td><td>(U)SIM wrong</td><td>(U)SIM卡错误</td></tr><tr><td>316</td><td>(U)SIM PUK required</td><td>需要(U)SIM PUK码</td></tr><tr><td>317</td><td>(U)SIM PIN2 required</td><td>需要(U)SIM PIN2码</td></tr><tr><td>318</td><td>(U)SIM PUK2 required</td><td>需要(U)SIM PUK2码</td></tr><tr><td>320</td><td>memory failure</td><td>内存不足</td></tr><tr><td>321</td><td>invalid memory index</td><td>无效内存索引</td></tr><tr><td>322</td><td>memory full</td><td>内存已满</td></tr><tr><td>330</td><td>SMSC address unknown</td><td>未知SMSC地址</td></tr><tr><td>331</td><td>no network service</td><td>无网络服务</td></tr><tr><td>332</td><td>network timeout</td><td>网络超时</td></tr><tr><td>500</td><td>unknown</td><td>未知原因</td></tr><tr><td>512</td><td>(U)SIM not ready</td><td>(U)SIM卡未就绪</td></tr><tr><td>513</td><td>message length exceeds</td><td>短消息长度过长</td></tr><tr><td>514</td><td>invalid request parameters</td><td>无效请求参数</td></tr><tr><td>515</td><td>ME storage failure</td><td>ME内存不足</td></tr><tr><td>517</td><td>invalid service mode</td><td>无效服务模式</td></tr><tr><td>528</td><td>more message to send state error</td><td>更多短消息发送状态错误</td></tr><tr><td>529</td><td>MO SMS is not allowed</td><td>MO短消息服务不允许</td></tr><tr><td>530</td><td>GPRS is suspended</td><td>GPRS停用</td></tr><tr><td>531</td><td>ME storage full</td><td>ME内存已满</td></tr></table>

# 12.7. URC 汇总


表 12：URC 汇总


<table><tr><td>序号</td><td>URC</td><td>含义</td><td>条件</td></tr><tr><td>1</td><td>+CREG: &lt;stat&gt;</td><td>指示 ME 注册状态</td><td>AT+CREG=1</td></tr><tr><td>2</td><td>+CREG: &lt;stat&gt;[,&lt;lac&gt;,&lt;ci&gt;[,&lt;Act]]</td><td>邻区更改后，指示当前网络是否已指示ME 状态，同时上报位置区号</td><td>AT+CREG=2</td></tr><tr><td>3</td><td>+CGREG: &lt;stat&gt;</td><td>指示 ME 的网络注册状态</td><td>AT+CGREG=1</td></tr><tr><td>4</td><td>+CGREG: &lt;stat&gt;[,&lt;lac&gt;,&lt;ci&gt;[,&lt;Act]]</td><td>指示 ME 的网络注册状态和位置信息</td><td>AT+CGREG=2</td></tr><tr><td>5</td><td>+CEREG: &lt;stat&gt;</td><td>指示 EPS 网络注册状态</td><td>AT+CEREG=1</td></tr><tr><td>6</td><td>+CEREG: &lt;stat&gt;[,&lt;lac&gt;,&lt;ci&gt;[,&lt;Act]]</td><td>指示 E-UTRAN 网络小区变化</td><td>AT+CEREG=2</td></tr><tr><td>7</td><td>+CTZV: &lt;tz&gt;</td><td>时区上报</td><td>AT+CTZR=1</td></tr><tr><td>8</td><td>+CTZE: &lt;tz&gt;,&lt;dst&gt;,&lt;time&gt;</td><td>扩展时区上报</td><td>AT+CTZR=2</td></tr><tr><td>9</td><td>+CMTI: &lt;mem&gt;,&lt;index&gt;</td><td>收到新短消息并保存至内存</td><td>AT+CNMI</td></tr><tr><td>10</td><td>+CMT: [&lt;alpha&gt;,&lt;length&gt;&lt;CR&gt;&lt;pdu&gt;</td><td>收到新短消息并直接输出到 TE（PDU模式）</td><td>AT+CNMI</td></tr><tr><td>11</td><td>+CMT: &lt;oa&gt;,[&lt;alpha&gt;,&lt;scts&gt;[,&lt;tooa&gt;,&lt;fo&gt;,&lt;pid&gt;,&lt;dcs&gt;,&lt;sc&gt;a&gt;,&lt;tosca&gt;,&lt;length&gt;]&lt;CR&gt;&lt;LF&gt;&lt;data&gt;</td><td>收到新短消息并直接输出到 TE（文本模式）</td><td>AT+CNMI</td></tr><tr><td>12</td><td>^HCMT: &lt;oa&gt;,&lt;scts&gt;,&lt;lang&gt;,&lt;fmt&gt;,&lt;length&gt;,&lt;prv&gt;,&lt;type&gt;,&lt;stat&gt;&lt;CR&gt;&lt;LF&gt;&lt;data&gt;</td><td>收到新短消息并直接输出到 TE</td><td>AT+CNMI</td></tr><tr><td>13</td><td>+CBM: &lt;length&gt;&lt;CR&gt;&lt;LF&gt;&lt;pdu&gt;</td><td>收到新 CBM 并直接输出（PDU 模式）</td><td>AT+CNMI</td></tr><tr><td>14</td><td>+CBM: &lt;sn&gt;,&lt;mid&gt;,&lt;dcs&gt;,&lt;page&gt;,&lt;pages&gt;&lt;CR&gt;&lt;LF&gt;&lt;data&gt;</td><td>收到新 CBM 并直接输出（文本模式）</td><td>AT+CNMI</td></tr><tr><td>15</td><td>+CDS: &lt;length&gt;&lt;CR&gt;&lt;LF&gt;&lt;pdu&gt;</td><td>收到新 CDS 并直接输出（PDU 模式）</td><td>AT+CNMI</td></tr><tr><td>16</td><td>+CDS: &lt;fo&gt;,&lt;mr&gt;,[,&lt;ra&gt;,[,&lt;tora&gt;,&lt;scts&gt;,&lt;dt&gt;,&lt;st&gt;</td><td>收到新 CDS 并直接输出（文本模式）</td><td>AT+CNMI</td></tr><tr><td>17</td><td>+CDSI: &lt;mem&gt;,&lt;index&gt;</td><td>收到新消息状态报告，并保存到内存</td><td>AT+CNMI</td></tr><tr><td>18</td><td>+COLP: &lt;number&gt;,&lt;type&gt;,[&lt;s
ubaddr&gt;],[&lt;satype&gt;],[&lt;alpha&gt;]</td><td>主叫时,在TE显示COL(被叫线路)</td><td>AT+COLP=1</td></tr><tr><td>19</td><td>NO CARRIER</td><td>PPP链路挂断</td><td>ATV1</td></tr><tr><td>20</td><td>+CRING</td><td>通过非请求结果码而非正常RING向TE指示来电</td><td>N/A</td></tr><tr><td>21</td><td>RING</td><td>来电铃音</td><td>N/A</td></tr><tr><td>22</td><td>+CFUN: 1</td><td>MT的所有功能均可用</td><td>N/A</td></tr><tr><td>23</td><td>+CPIN: &lt;state&gt;</td><td>(U)SIM卡PIN状态</td><td>N/A</td></tr><tr><td>24</td><td>+QIND: SMS DONE</td><td>SMS初始化完成</td><td>N/A</td></tr><tr><td>25</td><td>+QIND: PB DONE</td><td>电话簿初始化完成</td><td>N/A</td></tr><tr><td>26</td><td>+QIND: airplanestatus,&lt;statu
s&gt;</td><td>W_DISABLE#引脚状态变化</td><td>AT+QCFG="airplan
econtrol",1</td></tr><tr><td>27</td><td>+QIND: "csq",&lt;rssi&gt;,&lt;ber&gt;</td><td>信号强度和信道误码率变化</td><td>AT+QINDCFG="csq",
",1</td></tr><tr><td>28</td><td>+QIND: "datastatus",&lt;suspen
ded&gt;,&lt;reason&gt;</td><td>数据服务状态变化</td><td>AT+QINDCFG="dat
astatus",1</td></tr><tr><td>29</td><td>^MODE:&lt;main_mode&gt;,&lt;sub&gt;
mode&gt;
mode&gt;</td><td>指示网络主模式和子模式</td><td>AT+QINDCFG="mo
de",1</td></tr><tr><td>30</td><td>+QIND: "smsfull",&lt;storage&gt;</td><td>SMS存储已满</td><td>AT+QINDCFG="sm
sfull",1</td></tr><tr><td>31</td><td>+QIND: "act",&lt;actvalue&gt;</td><td>网络接入技术改变</td><td>AT+QINDCFG="act",
",1</td></tr><tr><td>32</td><td>+QIND: "SQI",&lt;RSRP&gt;,&lt;RSR
Q&gt;,&lt;SINR&gt;</td><td>参考信号接收功率、参考接收质量和信号
与干扰加噪声比改变</td><td>AT+QINDCFG="sqi",
",1</td></tr><tr><td>33</td><td>+QIND: PB DONE</td><td>传入电话本</td><td>AT+QINDCFG="ph
onebook",1</td></tr><tr><td>34</td><td>+QSIMSTAT: &lt;enable&gt;,&lt;insert
ed_status&gt;</td><td>(U)SIM卡移除或插入</td><td>AT+QSIMSTAT=1</td></tr><tr><td>35</td><td>^DSCI: &lt;id&gt;,&lt;dir&gt;,&lt;stat&gt;,&lt;typ
e&gt;,&lt;num_type&gt;</td><td>指示通话状态</td><td>AT^DSCI=1</td></tr><tr><td>36</td><td>POWERED DOWN</td><td>模块掉电</td><td>AT+QPOWD</td></tr><tr><td>37</td><td>+CGEV: REJECT &lt;PDP_typ
e&gt;,&lt;PDP_addr&gt;</td><td>向网络请求激活PDP,并被自动拒绝</td><td>AT+CGEREP=2,1</td></tr><tr><td>38</td><td>+CGEV: NW REACT &lt;PDP_t
ype&gt;,&lt;PDP_addr&gt;,[&lt;cid&gt;]</td><td>向网络请求PDP重新激活</td><td>AT+CGEREP=2,1</td></tr><tr><td>39</td><td>+CGEV: NW DEACT &lt;PDP_t
ype&gt;,&lt;PDP_addr&gt;,[&lt;cid&gt;]</td><td>网络强制去激活上下文</td><td>AT+CGEREP=2,1</td></tr><tr><td>40</td><td>+CGEV: ME DEACT &lt;PDP_t
ype&gt;,&lt;PDP_addr&gt;,[cid&gt;]</td><td>ME强制去激活上下文</td><td>AT+CGEREP=2,1</td></tr><tr><td>41</td><td>+CGEV: NW DETACH</td><td>网络强制去附着分组域</td><td>AT+CGEREP=2,1</td></tr><tr><td>42</td><td>+CGEV: ME DETACH</td><td>ME强制去附着分组域</td><td>AT+CGEREP=2,1</td></tr><tr><td>43</td><td>+CGEV: NW CLASS &lt;class&gt;</td><td>网络强制更改MS类别</td><td>AT+CGEREP=2,1</td></tr><tr><td>44</td><td>+CGEV: ME CLASS &lt;class&gt;</td><td>ME强制更改MS类别</td><td>AT+CGEREP=2,1</td></tr><tr><td>45</td><td>+CGEV: PDN ACT &lt;cid&gt;</td><td>GSM/UMTS中首要PDP上下文被激活</td><td>AT+CGEREP=2,1</td></tr><tr><td>46</td><td>+CGEV: PDN DEACT &lt;cid&gt;</td><td>GSM/UMTS中首要PDP上下文被去激活</td><td>AT+CGEREP=2,1</td></tr><tr><td>47</td><td>+QNETDEVSTATUS: &lt;status&gt;</td><td>网卡拨号状态</td><td>AT+QNETDEVCTL=&lt;type&gt;,&lt;cid&gt;,1</td></tr></table>

# 12.8. SMS 字符集转换

3GPP TS 23.038 DCS（数据编码方案）中针对 SMS 定义了三种字母表：GSM 7-bit 默认字母，8-bit数据和 UCS2（16-bit）。AT+CSMP 用于文本模式（AT+CMGF=1）下设置 DCS。文本模式下，DCS 和AT+CSCS 决定SMS文本输入和输出的方式。


表 13：SMS文本输入和输出方式


<table><tr><td>DCS</td><td>AT+CSCS</td><td>SMS 文本输入和输出方式</td></tr><tr><td>GSM 7-bit</td><td>GSM</td><td>输入或输出 GSM 字符集</td></tr><tr><td>GSM 7-bit</td><td>IRA</td><td>输入或输出 IRA 字符集。输入: UE 将 IRA 字符转换为 GSM 字符。输出: UE 将 GSM 字符转换为 IRA 字符。</td></tr><tr><td>GSM 7-bit</td><td>UCS2</td><td>输入或输出类似于 PDU 模式的十六进制字符串。因此,仅支持字符 0-9 和 A-F。输入: UE 将 UCS2 十六进制字符串转换为 GSM 字符。输出: UE 将 GSM 字符转换为 UCS2 十六进制字符串。</td></tr><tr><td>UCS2</td><td>-</td><td>忽略 AT+CSCS 值,输入或输出类似于 PDU 模式的十六进制字符串。仅支持字符 0-9 和 A-F。</td></tr><tr><td>8-bit</td><td>-</td><td>忽略 AT+CSCS 值,输入或输出类似于 PDU 模式的十六进制字符串。仅支持字符 0-9 和 A-F。</td></tr></table>


当 DCS 为 GSM 7-bit 时，需要进行输入或输出转换，详情参考如下表格。



表 14：输入转换表（DCS 为 GSM 7-bit 且 AT+CSCS="GSM"）


<table><tr><td>序号</td><td>0</td><td>1</td><td>2</td><td>3</td><td>4</td><td>5</td><td>6</td><td>7</td></tr><tr><td>0</td><td>00</td><td>10</td><td>20</td><td>30</td><td>40</td><td>50</td><td>60</td><td>70</td></tr><tr><td>1</td><td>01</td><td>11</td><td>21</td><td>31</td><td>41</td><td>51</td><td>61</td><td>71</td></tr><tr><td>2</td><td>02</td><td>12</td><td>22</td><td>32</td><td>42</td><td>52</td><td>62</td><td>72</td></tr><tr><td>3</td><td>03</td><td>13</td><td>23</td><td>33</td><td>43</td><td>53</td><td>63</td><td>73</td></tr><tr><td>4</td><td>04</td><td>14</td><td>24</td><td>34</td><td>44</td><td>54</td><td>64</td><td>74</td></tr><tr><td>5</td><td>05</td><td>15</td><td>25</td><td>35</td><td>45</td><td>55</td><td>65</td><td>75</td></tr><tr><td>6</td><td>06</td><td>16</td><td>26</td><td>36</td><td>46</td><td>56</td><td>66</td><td>76</td></tr><tr><td>7</td><td>07</td><td>17</td><td>27</td><td>37</td><td>47</td><td>57</td><td>67</td><td>77</td></tr><tr><td>8</td><td>08</td><td>18</td><td>28</td><td>38</td><td>48</td><td>58</td><td>68</td><td>78</td></tr><tr><td>9</td><td>09</td><td>19</td><td>29</td><td>39</td><td>49</td><td>59</td><td>69</td><td>79</td></tr><tr><td>A</td><td>0A</td><td>Submit</td><td>2A</td><td>3A</td><td>4A</td><td>5A</td><td>6A</td><td>7A</td></tr><tr><td>B</td><td>0B</td><td>Cancel</td><td>2B</td><td>3B</td><td>4B</td><td>5B</td><td>6B</td><td>7B</td></tr><tr><td>C</td><td>0C</td><td>1C</td><td>2C</td><td>3C</td><td>4C</td><td>5C</td><td>6C</td><td>7C</td></tr><tr><td>D</td><td>0D</td><td>1A</td><td>2D</td><td>3D</td><td>4D</td><td>5D</td><td>6D</td><td>7D</td></tr><tr><td>E</td><td>0E</td><td>1E</td><td>2E</td><td>3E</td><td>4E</td><td>5E</td><td>6E</td><td>7E</td></tr><tr><td>F</td><td>0F</td><td>1F</td><td>2F</td><td>3F</td><td>4F</td><td>5F</td><td>6F</td><td>7F</td></tr></table>


表 15：输出转换表（DCS 为 GSM 7-bit 且 AT+CSCS="GSM"）


<table><tr><td>序号</td><td>0</td><td>1</td><td>2</td><td>3</td><td>4</td><td>5</td><td>6</td><td>7</td></tr><tr><td>0</td><td>00</td><td>10</td><td>20</td><td>30</td><td>40</td><td>50</td><td>60</td><td>70</td></tr><tr><td>1</td><td>01</td><td>11</td><td>21</td><td>31</td><td>41</td><td>51</td><td>61</td><td>71</td></tr><tr><td>2</td><td>02</td><td>12</td><td>22</td><td>32</td><td>42</td><td>52</td><td>62</td><td>72</td></tr><tr><td>3</td><td>03</td><td>13</td><td>23</td><td>33</td><td>43</td><td>53</td><td>63</td><td>73</td></tr><tr><td>4</td><td>04</td><td>14</td><td>24</td><td>34</td><td>44</td><td>54</td><td>64</td><td>74</td></tr><tr><td>5</td><td>05</td><td>15</td><td>25</td><td>35</td><td>45</td><td>55</td><td>65</td><td>75</td></tr><tr><td>6</td><td>06</td><td>16</td><td>26</td><td>36</td><td>46</td><td>56</td><td>66</td><td>76</td></tr><tr><td>7</td><td>07</td><td>17</td><td>27</td><td>37</td><td>47</td><td>57</td><td>67</td><td>77</td></tr><tr><td>8</td><td>08</td><td>18</td><td>28</td><td>38</td><td>48</td><td>58</td><td>68</td><td>78</td></tr><tr><td>9</td><td>09</td><td>19</td><td>29</td><td>39</td><td>49</td><td>59</td><td>69</td><td>79</td></tr><tr><td>A</td><td>0D0A</td><td></td><td>2A</td><td>3A</td><td>4A</td><td>5A</td><td>6A</td><td>7A</td></tr><tr><td>B</td><td>0B</td><td></td><td>2B</td><td>3B</td><td>4B</td><td>5B</td><td>6B</td><td>7B</td></tr><tr><td>C</td><td>0C</td><td>1C</td><td>2C</td><td>3C</td><td>4C</td><td>5C</td><td>6C</td><td>7C</td></tr><tr><td>D</td><td>0D</td><td>1A</td><td>2D</td><td>3D</td><td>4D</td><td>5D</td><td>6D</td><td>7D</td></tr><tr><td>E</td><td>0E</td><td>1E</td><td>2E</td><td>3E</td><td>4E</td><td>5E</td><td>6E</td><td>7E</td></tr><tr><td>F</td><td>0F</td><td>1F</td><td>2F</td><td>3F</td><td>4F</td><td>5F</td><td>6F</td><td>7F</td></tr></table>


表 16：GSM 扩展字符（GSM 编码）


<table><tr><td>序号</td><td>0</td><td>1</td><td>2</td><td>3</td><td>4</td><td>5</td><td>6</td><td>7</td></tr><tr><td>0</td><td></td><td></td><td></td><td></td><td>1B40</td><td></td><td></td><td></td></tr><tr><td>1</td><td></td><td></td><td></td><td></td><td></td><td></td><td></td><td></td></tr><tr><td>2</td><td></td><td></td><td></td><td></td><td></td><td></td><td></td><td></td></tr><tr><td>3</td><td></td><td></td><td></td><td></td><td></td><td></td><td></td><td></td></tr><tr><td>4</td><td></td><td>1B14</td><td></td><td></td><td></td><td></td><td></td><td></td></tr><tr><td>5</td><td></td><td></td><td></td><td></td><td></td><td></td><td></td><td></td></tr><tr><td>6</td><td></td><td></td><td></td><td></td><td></td><td></td><td></td><td></td></tr><tr><td>7</td><td></td><td></td><td></td><td></td><td></td><td></td><td></td><td></td></tr><tr><td>8</td><td></td><td></td><td>1B28</td><td></td><td></td><td></td><td></td><td></td></tr><tr><td>9</td><td></td><td></td><td>1B29</td><td></td><td></td><td></td><td></td><td></td></tr><tr><td>A</td><td></td><td></td><td></td><td></td><td></td><td></td><td></td><td></td></tr><tr><td>B</td><td></td><td></td><td></td><td></td><td></td><td></td><td></td><td></td></tr></table>

<table><tr><td>C</td><td>1B3C</td></tr><tr><td>D</td><td>1B3D</td></tr><tr><td>E</td><td>1B3E</td></tr><tr><td>F</td><td>1B2F</td></tr></table>


表 17：输入转换表（DCS 为 GSM 7-bit 且 AT+CSCS="IRA"）


<table><tr><td>序号</td><td>0</td><td>1</td><td>2</td><td>3</td><td>4</td><td>5</td><td>6</td><td>7</td></tr><tr><td>0</td><td></td><td>20</td><td>20</td><td>30</td><td>00</td><td>50</td><td>20</td><td>70</td></tr><tr><td>1</td><td>20</td><td>20</td><td>21</td><td>31</td><td>41</td><td>51</td><td>61</td><td>71</td></tr><tr><td>2</td><td>20</td><td>20</td><td>22</td><td>32</td><td>42</td><td>52</td><td>62</td><td>72</td></tr><tr><td>3</td><td>20</td><td>20</td><td>23</td><td>33</td><td>43</td><td>53</td><td>63</td><td>73</td></tr><tr><td>4</td><td>20</td><td>20</td><td>02</td><td>34</td><td>44</td><td>54</td><td>64</td><td>74</td></tr><tr><td>5</td><td>20</td><td>20</td><td>25</td><td>35</td><td>45</td><td>55</td><td>65</td><td>75</td></tr><tr><td>6</td><td>20</td><td>20</td><td>26</td><td>36</td><td>46</td><td>56</td><td>66</td><td>76</td></tr><tr><td>7</td><td>20</td><td>20</td><td>27</td><td>37</td><td>47</td><td>57</td><td>67</td><td>77</td></tr><tr><td>8</td><td>backspace</td><td>20</td><td>28</td><td>38</td><td>48</td><td>58</td><td>68</td><td>78</td></tr><tr><td>9</td><td>20</td><td>20</td><td>29</td><td>39</td><td>49</td><td>59</td><td>69</td><td>79</td></tr><tr><td>A</td><td>0A</td><td>Submit</td><td>2A</td><td>3A</td><td>4A</td><td>5A</td><td>6A</td><td>7A</td></tr><tr><td>B</td><td>20</td><td>Cancel</td><td>2B</td><td>3B</td><td>4B</td><td>1B3C</td><td>6B</td><td>1B28</td></tr><tr><td>C</td><td>20</td><td>20</td><td>2C</td><td>3C</td><td>4C</td><td>1B2F</td><td>6C</td><td>1B40</td></tr><tr><td>D</td><td>0D</td><td>20</td><td>2D</td><td>3D</td><td>4D</td><td>1B3E</td><td>6D</td><td>1B29</td></tr><tr><td>E</td><td>20</td><td>20</td><td>2E</td><td>3E</td><td>4E</td><td>1B14</td><td>6E</td><td>1B3D</td></tr><tr><td>F</td><td>20</td><td>20</td><td>2F</td><td>3F</td><td>4F</td><td>11</td><td>6F</td><td>20</td></tr></table>


表 18：IRA 扩展字符


<table><tr><td>序号</td><td>A</td><td>B</td><td>C</td><td>D</td><td>E</td><td>F</td></tr><tr><td>0</td><td>20</td><td>20</td><td>20</td><td>20</td><td>7F</td><td>20</td></tr><tr><td>1</td><td>40</td><td>20</td><td>20</td><td>5D</td><td>20</td><td>7D</td></tr><tr><td>2</td><td>20</td><td>20</td><td>20</td><td>20</td><td>20</td><td>08</td></tr><tr><td>3</td><td>01</td><td>20</td><td>20</td><td>20</td><td>20</td><td>20</td></tr><tr><td>4</td><td>24</td><td>20</td><td>5B</td><td>20</td><td>7B</td><td>20</td></tr><tr><td>5</td><td>03</td><td>20</td><td>0E</td><td>20</td><td>0F</td><td>20</td></tr><tr><td>6</td><td>20</td><td>20</td><td>1C</td><td>5C</td><td>1D</td><td>7C</td></tr><tr><td>7</td><td>5F</td><td>20</td><td>09</td><td>20</td><td>20</td><td>20</td></tr><tr><td>8</td><td>20</td><td>20</td><td>20</td><td>0B</td><td>04</td><td>0C</td></tr><tr><td>9</td><td>20</td><td>20</td><td>1F</td><td>20</td><td>05</td><td>06</td></tr><tr><td>A</td><td>20</td><td>20</td><td>20</td><td>20</td><td>20</td><td>20</td></tr><tr><td>B</td><td>20</td><td>20</td><td>20</td><td>20</td><td>20</td><td>20</td></tr><tr><td>C</td><td>20</td><td>20</td><td>20</td><td>5E</td><td>07</td><td>7E</td></tr><tr><td>D</td><td>20</td><td>20</td><td>20</td><td>20</td><td>20</td><td>20</td></tr><tr><td>E</td><td>20</td><td>20</td><td>20</td><td>20</td><td>20</td><td>20</td></tr><tr><td>F</td><td>20</td><td>60</td><td>20</td><td>1E</td><td>20</td><td>20</td></tr></table>


表 19：输出转换表（DCS 为 GSM 7-bit 且 AT+CSCS="IRA"）


<table><tr><td>序号</td><td>0</td><td>1</td><td>2</td><td>3</td><td>4</td><td>5</td><td>6</td><td>7</td></tr><tr><td>0</td><td>40</td><td>20</td><td>20</td><td>30</td><td>A1</td><td>50</td><td>BF</td><td>70</td></tr><tr><td>1</td><td>A3</td><td>5F</td><td>21</td><td>31</td><td>41</td><td>51</td><td>61</td><td>71</td></tr><tr><td>2</td><td>24</td><td>20</td><td>22</td><td>32</td><td>42</td><td>52</td><td>62</td><td>72</td></tr><tr><td>3</td><td>A5</td><td>20</td><td>23</td><td>33</td><td>43</td><td>53</td><td>63</td><td>73</td></tr><tr><td>4</td><td>E8</td><td>20</td><td>A4</td><td>34</td><td>44</td><td>54</td><td>64</td><td>74</td></tr><tr><td>5</td><td>E9</td><td>20</td><td>25</td><td>35</td><td>45</td><td>55</td><td>65</td><td>75</td></tr><tr><td>6</td><td>F9</td><td>20</td><td>26</td><td>36</td><td>46</td><td>56</td><td>66</td><td>76</td></tr><tr><td>7</td><td>EC</td><td>20</td><td>27</td><td>37</td><td>47</td><td>57</td><td>67</td><td>77</td></tr><tr><td>8</td><td>F2</td><td>20</td><td>28</td><td>38</td><td>48</td><td>58</td><td>68</td><td>78</td></tr><tr><td>9</td><td>C7</td><td>20</td><td>29</td><td>39</td><td>49</td><td>59</td><td>69</td><td>79</td></tr><tr><td>A</td><td>0D0A</td><td></td><td>2A</td><td>3A</td><td>4A</td><td>5A</td><td>6A</td><td>7A</td></tr><tr><td>B</td><td>D8</td><td></td><td>2B</td><td>3B</td><td>4B</td><td>C4</td><td>6B</td><td>E4</td></tr><tr><td>C</td><td>F8</td><td>C6</td><td>2C</td><td>3C</td><td>4C</td><td>D6</td><td>6C</td><td>F6</td></tr><tr><td>D</td><td>0D</td><td>E6</td><td>2D</td><td>3D</td><td>4D</td><td>D1</td><td>6D</td><td>F1</td></tr><tr><td>E</td><td>C5</td><td>DF</td><td>2E</td><td>3E</td><td>4E</td><td>DC</td><td>6E</td><td>FC</td></tr><tr><td>F</td><td>E5</td><td>C9</td><td>2F</td><td>3F</td><td>4F</td><td>A7</td><td>6F</td><td>E0</td></tr></table>


表 20：GSM 扩展字符（ISO-8859-1/Unicode）


<table><tr><td>序号</td><td>0</td><td>1</td><td>2</td><td>3</td><td>4</td><td>5</td><td>6</td><td>7</td></tr><tr><td>0</td><td></td><td></td><td></td><td></td><td>7C</td><td></td><td></td><td></td></tr><tr><td>1</td><td></td><td></td><td></td><td></td><td></td><td></td><td></td><td></td></tr><tr><td>2</td><td></td><td></td><td></td><td></td><td></td><td></td><td></td><td></td></tr><tr><td>3</td><td></td><td></td><td></td><td></td><td></td><td></td><td></td><td></td></tr><tr><td>4</td><td></td><td>5E</td><td></td><td></td><td></td><td></td><td></td><td></td></tr><tr><td>5</td><td></td><td></td><td></td><td></td><td></td><td></td><td></td><td></td></tr><tr><td>6</td><td></td><td></td><td></td><td></td><td></td><td></td><td></td><td></td></tr><tr><td>7</td><td></td><td></td><td></td><td></td><td></td><td></td><td></td><td></td></tr><tr><td>8</td><td></td><td></td><td>7B</td><td></td><td></td><td></td><td></td><td></td></tr><tr><td>9</td><td></td><td></td><td>7D</td><td></td><td></td><td></td><td></td><td></td></tr></table>

<table><tr><td>A</td><td></td></tr><tr><td>B</td><td></td></tr><tr><td>C</td><td>5B</td></tr><tr><td>D</td><td>7E</td></tr><tr><td>E</td><td>5D</td></tr><tr><td>F</td><td>5C</td></tr></table>

由于 UCS2 字符集的低 8 位与 IRA 字符相同，所以：

⚫ DCS 等于 GSM 7-bit 且 AT+CSCS="UCS2"转换表与 AT+CSCS="IRA"相似。

⚫ fmt 等于 GSM 7-bit 且 AT+CSCS="GSM"转换表与 AT+CSCS="GSM"相似。

⚫ fmt 等于 GSM 7-bit 且 AT+CSCS $\circeq$ "IRA"转换表与 AT+CSCS="IRA"相似。

⚫ fmt 等于 GSM 7-bit 且 AT+CSCS $\circeq$ "UCS2"转换表与 AT+CSCS="IRA"相似。

SMS文本输入或输出的方式差异详情参考表13。

# 12.9. AT+CEER 扩展错误报告列表


表 21：AT+CEER扩展错误报告列表


<table><tr><td>CS域内部原因</td><td>中文含义</td></tr><tr><td>No cause information available (default)</td><td>无原因信息</td></tr><tr><td>Phone is offline</td><td>电话脱机</td></tr><tr><td>No service available</td><td>无服务</td></tr><tr><td>Network release, no reason given</td><td>网络释放，未指明原因</td></tr><tr><td>Received incoming call</td><td>接听来电</td></tr><tr><td>Client ended call</td><td>客户端结束通话</td></tr><tr><td>UIM not present</td><td>UIM不存在</td></tr><tr><td>Access attempt already in progress</td><td>接入尝试已存在</td></tr><tr><td>Access failure, unknown source</td><td>接入失败，未知源</td></tr><tr><td>Concur service not supported by network</td><td>网络不支持 Concur 服务</td></tr><tr><td>No response received from network</td><td>未接收到网络响应</td></tr><tr><td>GPS call ended for user call</td><td>终止 GPS 呼叫以支持用户呼叫</td></tr><tr><td>SMS call ended for user call</td><td>终止短消息呼叫以支持用户呼叫</td></tr><tr><td>Data call ended for emergency call</td><td>终止数据呼叫以支持紧急呼叫</td></tr><tr><td>Rejected during redirect or handoff</td><td>转接或切换时被拒绝</td></tr><tr><td>Lower-layer ended call</td><td>底层结束通话</td></tr><tr><td>Call origination request failed</td><td>主叫请求失败</td></tr><tr><td>Client rejected incoming call</td><td>客户端拒绝来电</td></tr><tr><td>Client rejected setup indication</td><td>客户端拒绝设置指示</td></tr><tr><td>Network ended call</td><td>网络结束通话</td></tr><tr><td>No funds available</td><td>无可用资金</td></tr><tr><td>No service available</td><td>无服务</td></tr><tr><td>Full service not available</td><td>全服务不可用</td></tr><tr><td>Maximum packet calls exceeded</td><td>超过最大分组通话数</td></tr><tr><td>Video connection lost</td><td>视频连接断开</td></tr><tr><td>Video protocol closed after setup</td><td>视频协议在安装后关闭</td></tr><tr><td>Video protocol setup failure</td><td>视频协议设置失败</td></tr><tr><td>Internal error</td><td>内部错误</td></tr><tr><td>CS域网络原因</td><td>中文含义</td></tr><tr><td>Unassigned/unallocated number</td><td>未分配的号码（空号）</td></tr><tr><td>No route to destination</td><td>无至目的地的路由</td></tr><tr><td>Channel unacceptable</td><td>不可接受的信道</td></tr><tr><td>Operator determined barring</td><td>运营者决定的闭锁业务</td></tr><tr><td>Normal call clearing</td><td>正常呼叫清除</td></tr><tr><td>User busy</td><td>用户忙</td></tr><tr><td>No user responding</td><td>无用户响应</td></tr><tr><td>User alerting, no answer</td><td>用户振铃, 无应答</td></tr><tr><td>Call rejected</td><td>呼叫被拒绝</td></tr><tr><td>Number changed</td><td>号码改变</td></tr><tr><td>Non selected user clearing</td><td>非选定用户清除</td></tr><tr><td>Destination out of order</td><td>终点故障</td></tr><tr><td>Invalid/incomplete number</td><td>无效/不完全的号码</td></tr><tr><td>Facility rejected</td><td>设施被拒绝</td></tr><tr><td>Response to status enquiry</td><td>对状态询问的响应</td></tr><tr><td>Normal, unspecified</td><td>正常, 未指定</td></tr><tr><td>No circuit/channel available</td><td>无电路/信道可用</td></tr><tr><td>Network out of order</td><td>网络故障</td></tr><tr><td>Temporary failure</td><td>临时故障</td></tr><tr><td>Switching equipment congestion</td><td>交换设备拥塞</td></tr><tr><td>Access information discarded</td><td>接入信息被丢弃</td></tr><tr><td>Requested circuit/channel not available</td><td>请求的电路/信道不可用</td></tr><tr><td>Resources unavailable, unspecified</td><td>资源不可用, 未指定</td></tr><tr><td>Quality of service unavailable</td><td>服务质量不可用</td></tr><tr><td>Requested facility not subscribed</td><td>请求设备未预定</td></tr><tr><td>Incoming calls barred within the CUG</td><td>CUG 内的来电阻断</td></tr><tr><td>Bearer capability not authorized</td><td>承载容量未批准</td></tr><tr><td>Bearer capability not available</td><td>承载容量当前不可用</td></tr><tr><td>Service-option not available</td><td>服务/选择不可用</td></tr><tr><td>Bearer service not implemented</td><td>承载服务未实施</td></tr><tr><td>ACM &gt;= ACM max</td><td>ACM 等同或大于 ACM max</td></tr><tr><td>Requested facility not implemented</td><td>请求设备未实施</td></tr><tr><td>Only RDI bearer is available</td><td>仅RDI承载可用</td></tr><tr><td>Service/option not implemented</td><td>服务/选择未实施</td></tr><tr><td>Invalid transaction identifier value</td><td>无效交易标识符</td></tr><tr><td>User not member of CUG</td><td>用户非CUG成员</td></tr><tr><td>Incompatible destination</td><td>不兼容的目的地</td></tr><tr><td>Invalid transit network selection</td><td>无效转接网选择</td></tr><tr><td>Semantically incorrect message</td><td>语义错误消息</td></tr><tr><td>Invalid mandatory information</td><td>无效强制信息</td></tr><tr><td>Message non-existent/not implemented</td><td>消息不存在或未实施</td></tr><tr><td>Message type not compatible with state</td><td>消息类型与协议状态不兼容</td></tr><tr><td>IE non-existent/not implemented</td><td>信息元素不存在或未实施</td></tr><tr><td>Conditional IE error</td><td>条件IE错误</td></tr><tr><td>Message not compatible with state</td><td>消息与协议状态不兼容</td></tr><tr><td>Recovery on timer expiry</td><td>计时器到时恢复</td></tr><tr><td>Protocol error, unspecified</td><td>协议错误，未指定</td></tr><tr><td>Interworking, unspecified</td><td>互通，未指定</td></tr><tr><td>CS域网络拒绝</td><td>中文含义</td></tr><tr><td>IMSI unknown in HLR</td><td>HLR未定义该IMSI</td></tr><tr><td>Illegal MS</td><td>非法MS</td></tr><tr><td>IMSI unknown in VLR</td><td>VLR未定义该IMSI</td></tr><tr><td>IMEI not accepted</td><td>不可接受的IMEI</td></tr><tr><td>Illegal ME</td><td>非法ME</td></tr><tr><td>GPRS services not allowed</td><td>不允许的GPRS服务</td></tr><tr><td>GPRS and non GPRS services not allowed</td><td>不允许的GPRS及非GPRS服务</td></tr><tr><td>MS identity cannot be derived</td><td>无法获取用户身份</td></tr><tr><td>Implicitly detached</td><td>用户隐式分离</td></tr><tr><td>PLMN not allowed</td><td>不允许的 PLMN</td></tr><tr><td>Location area not allowed</td><td>不允许的位置区域</td></tr><tr><td>Roaming not allowed</td><td>不允许漫游</td></tr><tr><td>GPRS services not allowed in PLMN</td><td>当前的 PLMN 不允许 GPRS 服务</td></tr><tr><td>No suitable cells in location area</td><td>本位置区不存在匹配的小区</td></tr><tr><td>MSC temporary not reachable</td><td>MSC 暂时不可达</td></tr><tr><td>Network failure</td><td>网络错误</td></tr><tr><td>MAC failure</td><td>MAC 错误</td></tr><tr><td>Synch failure</td><td>同步失败</td></tr><tr><td>Congestion</td><td>拥塞</td></tr><tr><td>GSM authentication unacceptable</td><td>GSM 鉴权失败</td></tr><tr><td>Service option not supported</td><td>不支持的服务选择</td></tr><tr><td>Requested service option not subscribed</td><td>为预定请求的服务选择</td></tr><tr><td>Service option temporary out of order</td><td>服务选择暂时故障</td></tr><tr><td>Call cannot be identified</td><td>呼叫无法识别</td></tr><tr><td>No PDP context activated</td><td>无激活的 PDP 上下文</td></tr><tr><td>Semantically incorrect message</td><td>语义错误消息</td></tr><tr><td>Invalid mandatory information</td><td>无效强制信息</td></tr><tr><td>Message type non-existent</td><td>消息类型不存在</td></tr><tr><td>Message type not compatible with state</td><td>消息类型与协议状态不兼容</td></tr><tr><td>Information element non-existent</td><td>信息元素不存在</td></tr><tr><td>Message not compatible with state</td><td>消息与协议状态不兼容</td></tr><tr><td>RR release indication</td><td>RR 释放指示</td></tr><tr><td>RR random access failure</td><td>RR 随机接入失败</td></tr><tr><td>RRC release indication</td><td>RRC 释放指示</td></tr><tr><td>RRC close session indication</td><td>RRC 关闭会话指示</td></tr><tr><td>RRC open session failure</td><td>RRC 打开会话失败</td></tr><tr><td>Low level failure</td><td>底层错误</td></tr><tr><td>Low level failure no radial allowed</td><td>底层错误，不允许重拨</td></tr><tr><td>Invalid SIM</td><td>无效 SIM 卡</td></tr><tr><td>No service</td><td>无服务</td></tr><tr><td>Timer T3230 expired</td><td>定时器 T303 过期</td></tr><tr><td>No cell available</td><td>无小区可用</td></tr><tr><td>Wrong state</td><td>错误状态</td></tr><tr><td>Access class blocked</td><td>接入类型受阻</td></tr><tr><td>Abort message received</td><td>接收到中止消息</td></tr><tr><td>Other causes</td><td>其他原因</td></tr><tr><td>Timer T303 expired</td><td>定时器 T303 过期</td></tr><tr><td>No resources</td><td>无资源</td></tr><tr><td>Release pending</td><td>待释放</td></tr><tr><td>Invalid user data</td><td>无效用户数据</td></tr><tr><td>PS域内部原因</td><td>中文含义</td></tr><tr><td>Invalid connection identifier</td><td>无效连接标识符</td></tr><tr><td>Invalid NSAPI</td><td>无效 NSAPI</td></tr><tr><td>Invalid primary NSAPI</td><td>无效首选 NSAPI</td></tr><tr><td>PDP establish timeout</td><td>PDP 创建超时</td></tr><tr><td>Invalid field</td><td>无效字段</td></tr><tr><td>SDCP failure</td><td>SDCP 失败</td></tr><tr><td>RAB setup failure</td><td>RAB 设置失败</td></tr><tr><td>No GPRS context</td><td>无 GPRS 上下文</td></tr><tr><td>PDP activate timeout</td><td>PDP 激活超时</td></tr><tr><td>PDP modify timeout</td><td>PDP 修改超时</td></tr><tr><td>PDP inactive max timeout</td><td>PDP不活跃最大时间超时</td></tr><tr><td>PDP lower layer error</td><td>PDP底层错误</td></tr><tr><td>PDP duplicate</td><td>PDP重复</td></tr><tr><td>Access technology change</td><td>接入技术改变</td></tr><tr><td>PDP unknown reason</td><td>PDP未知原因</td></tr><tr><td>PS域网络原因</td><td>中文含义</td></tr><tr><td>LLC or SNDCP failure</td><td>LLC或SDNCP错误</td></tr><tr><td>Insufficient resources</td><td>资源不足</td></tr><tr><td>Missing or unknown APN</td><td>丢失或未知APN</td></tr><tr><td>Unknown PDP address or PDP type</td><td>未知PDP地址或PDP类型</td></tr><tr><td>User authentication failed</td><td>用户鉴权失败</td></tr><tr><td>Activation rejected by GGSN</td><td>激活请求被GGSN拒绝</td></tr><tr><td>Activation rejected, unspecified</td><td>激活请求被拒绝，未指定</td></tr><tr><td>Service option not supported</td><td>不支持的服务选择</td></tr><tr><td>Requested service option not subscribed</td><td>未预定请求的服务选择</td></tr><tr><td>Service option temporary out of order</td><td>服务选择暂时故障</td></tr><tr><td>NSAPI already used (not sent)</td><td>NSAPI已被占用（未发送）</td></tr><tr><td>Regular deactivation</td><td>常规去激活</td></tr><tr><td>QoS not accepted</td><td>不接受的服务质量</td></tr><tr><td>Network failure</td><td>网络错误</td></tr><tr><td>Reactivation required</td><td>需重新激活</td></tr><tr><td>Feature not supported</td><td>功能不支持</td></tr><tr><td>Semantic error in the TFT operation</td><td>TFT操作语义错误</td></tr><tr><td>Syntactical error in the TFT operation</td><td>TFT操作语法错误</td></tr><tr><td>Unknown PDP context</td><td>未知PDP上下文</td></tr><tr><td>PDP context without TFT already activated</td><td>无TFT的PDP上下文已被激活</td></tr><tr><td>Semantic errors in packet filter</td><td>分组过滤器语义错误</td></tr><tr><td>Syntactical errors in packet filter</td><td>分组过滤器语法错误</td></tr><tr><td>Invalid transaction identifier</td><td>无效交易标识符</td></tr><tr><td>Semantically incorrect message</td><td>语义错误信息</td></tr><tr><td>Invalid mandatory information</td><td>无效强制信息</td></tr><tr><td>Message non-existent/not implemented</td><td>消息不存在或未实施</td></tr><tr><td>Message type not compatible with state</td><td>消息类型与协议状态不兼容</td></tr><tr><td>IE non-existent/not implemented</td><td>信息元素不存在或未实施</td></tr><tr><td>Conditional IE error</td><td>条件IE错误</td></tr><tr><td>Message not compatible with state</td><td>消息与协议状态不兼容</td></tr><tr><td>Protocol error, unspecified</td><td>协议错误，未指定</td></tr></table>