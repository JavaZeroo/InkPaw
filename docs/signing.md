# InkPaw Windows 签名与发布

**当前目标是 GitHub Actions 发布一个可直接运行的 `InkPaw.exe`。** 若以中国大陆个人开发者身份申请，建议先向 SSL.com 申请 IV Code Signing 与 eSigner 的资格预审。备选是 Certum Standard Code Signing。两家都提供个人产品，但查到的官方页面没有明确保证接受中国大陆自然人、证件和付款方式。收到书面确认后再下单。若实名出现在公开文件里不可接受，应先决定未来的企业发行主体。

代码签名让 Windows 核验发布者和文件完整性。新签名仍可能遇到 SmartScreen 提醒，购买 EV 证书也不保证消除提示。签发证书不会授予[角色、音效等素材的商业权利](distribution.md)。参考[微软的 Windows 签名选项](https://learn.microsoft.com/en-us/windows/apps/package-and-deploy/code-signing-options)。

## 免费方案与适用范围

**验证 1.18.0 的构建来源。** 版本标签工作流核对发布说明中的 SHA-256 后，用 GitHub 官方的 [artifact attestations](https://docs.github.com/en/actions/how-tos/secure-your-work/use-artifact-attestations/use-artifact-attestations) 为同一份 EXE 记录来源。证明由 GitHub 保存，不改动下载文件，不增加 Release 附件。安装 GitHub CLI 后，在下载目录运行以下命令，核对仓库、版本标签和工作流。

```powershell
gh attestation verify .\InkPaw.exe --repo JavaZeroo/InkPaw --source-ref refs/tags/v1.18.0 --signer-workflow JavaZeroo/InkPaw/.github/workflows/windows.yml
```

这项检查可独立于 Windows 运行。EXE 尚无 Authenticode 发布者签名，SmartScreen 仍可能提示。后续版本请替换命令中的标签。

**申请免费开源签名。** [SignPath Foundation 申请入口](https://signpath.org/apply)面向符合条件的开源项目，证书的发布者名称是基金会。按[项目条款](https://signpath.org/terms)，须逐项检查组件的开源许可、商业双授权限制、项目维护与发布记录，并落实多因素认证、公开签名政策和签名审批。当前[素材台账](distribution.md)仍有待核项，尤其是四个音效。实际申请前先解决每项授权或移除受限内容，并请基金会评估商业计划。获批前不能宣称已具备签发资格。

**商店签名。** [Microsoft Store 代签](https://learn.microsoft.com/en-us/windows/apps/package-and-deploy/code-signing-options)适用于通过审核的商店 MSIX。GitHub 上的独立 EXE 需要另外处理。微软自签测试证书只适用于明确配置了信任的测试设备，不建议要求下载者安装私人根证书。

## 先选合适的主体与渠道

| 路线 | 适用性和限制 |
| --- | --- |
| [SSL.com IV Code Signing](https://www.ssl.com/products/software-integrity/code-signing/iv/) + [eSigner for Code](https://www.ssl.com/products/software-integrity/signing-service/) | 支持个人实名。云端硬件安全模块保管私钥，官方支持对 Windows EXE 使用 GitHub Actions。询价时同时确认签名订阅、配额、是否支持自动签名及需要怎样批准每次发布。 |
| [Certum Standard Code Signing in the Cloud](https://shop.certum.eu/standard-code-signing-in-the-cloud.html) | 支持自然人。SimplySign 使用手机生成访问码，并通过桌面客户端连接云端智能卡。须单独确认能否用于托管 Windows 运行器及计划的批准方式。其[个人验证要求](https://support.certum.eu/en/code-signing-required-documents/)包括本人名下的公共事业账单。该页明确商业分发可导致 Open Source 专用证书被撤销，因此本项目按商业目标评估 Standard。 |
| [Microsoft Artifact Signing](https://learn.microsoft.com/en-us/azure/artifact-signing/quickstart) | 当前 Public Trust 个人申请仅对美国和加拿大开放，组织支持清单也未列中国大陆。Private Trust 用于自管信任环境，不能让普通用户的 Windows 自动信任该 EXE。 |
| 企业发行 | 若将来有确定的注册主体，重新核实 [SSL.com OV](https://www.ssl.com/guide/code-signing-certificates-cloud-signing-options-and-signing-operations-integration/) 或 [Certum Standard](https://support.certum.eu/en/code-signing-required-documents/) 对该主体和地区的受理、登记资料与授权代表要求。更换主体要重新审核证书、发布者名和指纹。 |
| Microsoft Store | 若可接受额外的商店安装渠道，MSIX 经审核后由微软重新签包。这个签名不会加到 GitHub 下载的裸 EXE 上。详见下文。 |

[SSL.com 订购页](https://www.ssl.com/products/software-integrity/signing-service/)在查阅时显示 IV 证书 129 美元/年、eSigner Tier 1 显示 15 美元/月，另列新证优惠。[Certum Standard 云版](https://shop.certum.eu/standard-code-signing-in-the-cloud.html)显示 209 欧元起。两家计费周期、服务范围和自动化方式不同，结算前确认税费、最低订阅期、续费和退款条款。

### 付款前的预审

使用 [SSL.com 身份核验指南](https://www.ssl.com/guide/identity-validation-for-ssl-com-certificates-a-complete-guide/)列出的支持入口或 [Certum 官方联系页](https://www.certum.eu/en/contact/)。第一封询问信只描述项目和地区，不附证件。可直接使用下面的文字。

> I am an individual developer residing in mainland China, with no registered company. Can you issue a publicly trusted individual Windows Authenticode code signing certificate for commercial distribution of a portable EXE? Which Chinese identity documents, address proofs and translations do you accept? What verified name and address fields will be visible in the certificate? Can I use your cloud signing service on GitHub-hosted Windows runners with release approval and RFC 3161 timestamps? Please confirm any regional restrictions, the total first-year and renewal costs, and refund terms if verification fails.

只有通过 CA 指定的受保护流程提交核验材料。保存受理答复、服务条款与续订日期。仓库、Issue、构建日志和聊天中不要放身份证明、账单、签名授权信息或私钥。个人证书会显示经核实的姓名，提前确认公开字段和拼写。

## 接入现有发布流程

1. 继续在 [Windows 工作流](../.github/workflows/windows.yml) 中运行两次独立构建，比较**签名前** SHA-256。只把通过测试的公开程序交给签名步骤。
2. 取得资格后，用选定 CA 支持的方式签名。托管 Windows 任务运行在 [GitHub 提供的虚拟机](https://docs.github.com/en/actions/reference/runners/github-hosted-runners)上，无法直接使用开发者电脑插着的 USB 令牌。优先评估[云签名集成](https://www.ssl.com/how-to/cloud-code-signing-integration-with-github-actions/)。只有物理令牌时，需要隔离的受控签名环境，再由 Actions 校验并发布。避免把带令牌的机器接到公开仓库的任意 PR 任务。
3. 仅允许核准的发布标签触发生产签名，设置[受保护部署环境](https://docs.github.com/en/actions/how-tos/deploy/configure-and-manage-deployments/manage-environments)和发布审批。普通 PR 和预演使用无签名权限的任务。按[微软签名指南](https://learn.microsoft.com/en-us/windows/win32/seccrypto/using-signtool-to-sign-a-file)选择 SHA-256 文件摘要、RFC 3161 时间戳和 SHA-256 时间戳摘要。使用 CA 确认的时间戳服务。
4. 对**已签名**文件独立验签，使用事先从 CA 公开证书核对并固定的叶证书指纹。新证续期或换证前先复核公开证书并更新指纹。禁止从待发布文件本身自动生成预期指纹。
5. 将签后 SHA-256 写入用户可见的发布说明。签名和时间戳会改变文件内容，保留签前哈希用于复现记录。若要求签名，任何签名、证书、时间戳或文件校验失败都应停止发布。只有完成校验的 `InkPaw.exe` 可作为 Release 附件。
6. 从版本直链和 Latest 入口分别下载，核对文件版本及签后哈希，在干净的 Windows 10 和 11 环境复验。记录签名显示、首次启动、升级、退出后指针恢复、回退和卸载结果。需要回退时使用已验签的旧版本，保留原版本下载链接。

### 验签命令

在 Windows 上安装含 SignTool 的 Windows SDK。将 `$publisherPin` 设为已核对的公开叶证书 DER 的 64 位十六进制 SHA-256，或 Windows 证书属性中 40 位的传统指纹。后者仅用于识别证书。首次验签读取签后文件哈希，回读下载件时再传 `-ExpectedSHA256`。

```powershell
$publisherPin = Read-Host 'Approved signer certificate fingerprint'
$verified = .\tools\verify-signature.ps1 -Path .\InkPaw.exe -ExpectedThumbprint $publisherPin -RequireSignTool
$verified.SHA256
.\tools\verify-signature.ps1 -Path .\download\InkPaw.exe -ExpectedThumbprint $publisherPin -ExpectedSHA256 $verified.SHA256 -RequireSignTool
```

[验签脚本](../tools/verify-signature.ps1)只读文件，不执行目标程序。它检查 PE 头、Windows 报告的有效内嵌 Authenticode 签名、时间戳证书、预期签名证书和可选文件哈希。[PowerShell 的签名查询](https://learn.microsoft.com/en-us/powershell/module/microsoft.powershell.security/get-authenticodesignature)可能优先返回系统目录签名，本项目只接受嵌入 EXE 的签名。发布时加 `-RequireSignTool`，脚本会从标准安装位置调用 [Windows SDK SignTool](https://learn.microsoft.com/en-us/windows/win32/seccrypto/signtool)，执行 `verify /pa /all /tw /q`，缺工具、错误或警告均失败。未传该开关时只做本机初检。签名算法、时间戳协议和服务地址还需在签名服务配置及签发记录中核对。

## Microsoft Store 备选

先按[账号类型说明](https://learn.microsoft.com/en-us/windows/apps/publish/partner-center/partner-center-developer-account)确认真实主体与地区。微软将业余、非经营性项目列入个人账号场景，将从事经营活动的独立开发者列入公司账号场景，且目前不支持个人账号直接转换为公司账号。商业计划应先向 Partner Center 核实可接受的中国大陆经营主体、销售地区和收款资格。

若能采用 [MSIX](https://learn.microsoft.com/en-us/windows/msix/package/signing-package-overview)，申请包标识、打包桌面程序，在测试机确认托盘、守护进程、登录启动、升级和设置迁移。提交商店审核后由微软签署商店包。若改走 [Store 的 EXE/MSI 安装器入口](https://learn.microsoft.com/en-us/windows/apps/publish/publish-your-app/msi/app-package-requirements)，需提供经过受信任 CA 签名的独立静默安装器及已签名的相关 PE 文件，并维护不可替换的版本化 HTTPS 下载地址。当前便携 EXE 不具备该安装行为。
