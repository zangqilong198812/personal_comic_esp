# Oat · 漫画日记

[网站](https://oat.rethinking.art/) · [注册](https://oat.rethinking.art/signup) · [日记](https://oat.rethinking.art/journal)

前端使用 React、TypeScript、Vite 和 Three.js。Worker 以 Hono 提供 API，通过 Better Auth 和 D1 管理登录会话。D1 保存日记元数据及文字，私有 R2 保存录音和漫画。设备本地控制台与云端账号彼此独立。

## 使用

1. 邮箱和密码注册。尚未接入发信服务，试用时请妥善保存密码。目前不会验证邮箱所有权。不要把试用账号用作敏感资料的唯一存档。
2. 选择日期，填标题，加一段话或一份录音，点保存。设备录音先在热点控制页下载 WAV，切回互联网后再上传。浏览器录音上限 120 秒，单个文件上限 8 MiB，单账号上限 100 条。
3. 选择生成漫画并确认。仅有录音时 Workers AI 先用 Whisper 转写，有文字时使用文字。Llama 提取分镜，再由 FLUX Schnell 生成整页。模型可能虚构细节，分格和人物一致性无法保证。全站 UTC 每天最多 5 次尝试，失败也计入。生成期间保持页面打开。
4. 日历中有圆点的日期包含日记。删除会移除对应 R2 对象和 D1 日记。导出需要保留的资料后再删除。

## 本地开发

使用 Node.js 24。在 web 目录运行以下命令。生产环境与本地使用不同的随机密钥。不要提交 .dev.vars 或导出的数据。

```sh
npm ci
test -f .dev.vars || (umask 077 && printf 'BETTER_AUTH_SECRET=%s\nORIGIN=http://localhost:8787\n' "$(openssl rand -hex 32)" > .dev.vars)
npx wrangler d1 migrations apply oat-journal-db --local
npm run dev
```

打开 http://localhost:8787 。在另一个终端运行 `node smoke.mjs` 进行双账号权限测试。使用合成静音 WAV，默认不调用 AI。开发时 AI 需要远端绑定和已授权的 Cloudflare 账号，调用会占用配额。完全离线时可在构建后运行 `npx wrangler dev --local`，此时生图不可用。

## 部署与可选服务

wrangler.jsonc 指向本项目的 Cloudflare 资源。新环境要创建独立 D1 和私有 R2，更新绑定、Worker 名和 ORIGIN。生产密钥使用 `npx wrangler secret put BETTER_AUTH_SECRET`，不要在每次部署时轮换。执行 `npx wrangler d1 migrations apply oat-journal-db --remote` 和 `npm run deploy`。

- Google 登录需要 GOOGLE_CLIENT_ID 和 GOOGLE_CLIENT_SECRET。回调地址为 https://oat.rethinking.art/api/auth/callback/google 。第三方登录不会自动合并同名邮箱账号。
- 邮件验证与密码重置需要 RESEND_API_KEY 和 MAIL_FROM（已验证域的发件地址）。每个值通过 `npx wrangler secret put 变量名` 设置。两个值齐备后，邮箱登录将要求验证，已有未验证账号登录时可收到验证信。先在测试环境验证投递。
- 用户主动绑定后才接收吊坠自动上传。仅在用户确认后执行单次 AI 请求。大规模开放前需完善反滥用、删除账号、数据保留和成本告警策略。

## 正式域名

主站使用 `oat.rethinking.art`。旧 Workers 地址的 GET 和 HEAD 请求会保留路径和查询参数跳转。登录会话仅在所属域名生效，换域名后需重新登录。部署到其他账号时也要调整自定义域名和旧地址跳转规则。

首页使用原创海边列车插画。标题字体为 Ma Shan Zheng（[授权文件](public/brush-LICENSE.txt)），由 Google Fonts 按实际标题字符提供子集。修改标题后需补齐对应字形。

## 吊坠同步

使用 [设备手册](../docs/device.md) 绑定。将 0002_device.sql 应用到 D1 后再发布。登录用户在 /api/device 创建、轮换和撤销上传密钥。服务端仅存摘要，上传接口 POST /api/ingest 接受 Bearer 密钥和 Ogg Opus 二进制，使用 X-Oat-Clip 片段号去重。每账号最多保留 1000 条设备录音。R2 保持私有，删除日记时留下去重记录。自行部署需同步修改固件 src/radio.h 的 HTTPS 地址。

本地回归测试使用 FFmpeg 生成 1 秒静音。完成本地迁移和 npm run build 后运行下列命令，另开终端在 web 目录执行 `node device-test.mjs`。脚本固定请求本机，不会调用 AI。

```sh
npx wrangler dev --local --port 8796 --var ORIGIN:http://localhost:8796
```
