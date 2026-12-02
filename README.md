# iPhone Notify for Linux

在 Linux 桌面（Deepin / DDE 测试）上收 iPhone 的短信、应用通知和来电，
用一个小小的手机比例窗口看历史，托盘图标提示未读数，可选转发到远端。

全部能力都来自 [BlueFerry](https://github.com/)（`io.weirdware.BlueFerry`）暴露的
D-Bus 接口，本项目只做采集、落地和展示，不解蓝牙协议。

## 组成

```
BlueFerry (蓝牙 ANCS + MAP + CallHistory)
        │  D-Bus
        ▼
collector/phone-notify-collect     常驻：订阅 ANCS 通知、轮询 MAP 短信与通话记录
        │  写 ~/.local/share/phone-notify/history.jsonl
        │      ~/.local/state/phone-notify/status.json
        ├───────────────► ui/phone-notify-ui       GTK3 面板（手机比例窗口）
        └───────────────► dock-plugin/            DDE 任务栏插件（未读角标 / tooltip）
```

## 功能

| 功能 | 来源 | 说明 |
|---|---|---|
| 短信收发 | MAP | 读历史、收新信；面板内可直接回复 |
| App 通知 | ANCS | 微信、企业微信、夸克等全量镜像（需在 iPhone 上把相应 App 的通知权限给 BlueFerry） |
| 通话记录 | CallHistory1 | 来电/呼出/未接，未接红色标记；首次需 `UnlockStorage` 解锁 keyring |
| 手机电量 | Messages1.GetStatus | 面板状态栏 + 托盘 tooltip |
| 媒体控制 | Media1 | 面板顶部出现播放条（仅 iPhone 正在播放时） |
| 验证码 | — | 自动识别「验证码/code」后的 4~8 位数字（正文和标题都扫），一键只复制数字 |
| 搜索 / 筛选 | — | 关键词搜索 + 一级分类（全部/短信/电话/未接来电/应用通知） |
| 远端推送 | — | webhook / ntfy / bark，实时事件转发 |

## 依赖

- BlueFerry（提供 D-Bus 服务；`blueferry` 命令可用）
- `python3-gi`、`gir1.2-gtk-3.0`、`python3-dbus`、`libnotify-bin`
- DDE（仅托盘插件需要，`dde-dock` 提供 `PluginsItemInterfaceV2`）

Deepin 25 上装依赖：

```bash
sudo apt install python3-gi gir1.2-gtk-3.0 python3-dbus libnotify-bin
```

## 安装

```bash
git clone https://github.com/<you>/iphone-notify-linux.git
cd iphone-notify-linux

mkdir -p ~/.local/bin ~/.config/systemd/user
install -m 755 collector/phone-notify-collect  ~/.local/bin/
install -m 755 ui/phone-notify-ui               ~/.local/bin/
install -m 755 scripts/phone-notify-toggle.sh   ~/.local/bin/
install -m 644 systemd/phone-notify-collect.service ~/.config/systemd/user/

systemctl --user daemon-reload
systemctl --user enable --now phone-notify-collect.service
```

托盘插件（可选，DDE）：

```bash
cd dock-plugin && cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j
sudo install -m 755 build/plugins/libdde-phone-notify-plugin.so \
     /usr/lib/dde-dock/plugins/dde-phone-notify-plugin.so
systemctl --user restart dde-shell@DDE.service
```

## 配置

远端推送在 `~/.config/phone-notify/config.json`，三项任选，留空则只落本地：

```json
{
  "webhook_url": "",
  "ntfy": "https://ntfy.sh/your-topic",
  "bark": "https://api.day.app/your-key",
  "timeout": 10
}
```

- `webhook_url`：POST JSON `{source, app, title, body, kind, ts}`
- `ntfy`：纯文本 body + Title 头，手机装 ntfy App 即可收
- `bark`：iOS 推送

指向 `127.0.0.1` / 内网地址时自动绕过 `http_proxy`。

## 数据位置

| 路径 | 内容 |
|---|---|
| `~/.local/share/phone-notify/history.jsonl` | 全部通知、短信、通话记录（每行一条 JSON） |
| `~/.local/state/phone-notify/status.json` | 连接状态、电量、未读数 |
| `~/.local/state/phone-notify/seen.json` | UI 读到的时间戳 |
| `~/.local/state/phone-notify/sms_seen.json` | MAP 去重 |
| `~/.local/state/phone-notify/call_seen.json` | 通话记录去重 |

## 已知限制

- **ANCS 必须蓝牙在范围内**：手机带出门，电脑这边就没有新事件；远端推送只是「在家收了再转发」，不是远程拉取。
- **媒体轮询间隔 ≥ 20s**：BlueFerry 对 `Media1` 有速率限制，低于这个值会持续 `RateLimited`。
- **个人热点**：`Tether1` 接口存在，但实测 `Connect()` 落到 `failed / activation-failed`（NetworkManager 侧 PAN 未配好），未启用。
- **通话控制**（Calls1，oFono 拨打/接听）未启用，只做来电记录展示。

## 实现要点

- 验证码正则必须锚定关键词 `(?:验证码|动态码|校验码|code)\s*[^0-9]{0,8}(\d{4,8})`，
  否则会把 15 位服务号码切成 8 位当成验证码。
- `Gtk.ComboBoxText` 的最小宽度会被选项撑到 293px，直接把窗口顶宽；
  筛选用 `Gtk.Button + Gtk.Menu` 代替。
- `Gtk.Box` 是 no-window widget，CSS `background-image` 画不出来（只有阴影生效）；
  要背景色/渐变必须用 `Gtk.EventBox`。
- 无装饰窗口里 `Gtk.Popover` 会被点击事件的 grab 时序立刻关掉，`Gtk.Menu` 才稳定。
- 窗口客户区按 iPhone 面板比例 `2622:1206`（1:2.175）定尺寸，400×870。
- **`GLib.idle_add(fn)` 的回调返回 True 会无限重新排期**。把内部 `return True`（定时器语义）
  的函数直接喂进去，就变成永不停止的空转循环：面板因此烧掉 35% CPU、采集器 16%。
  统一用 `lambda: (fn(), False)[1]` 包一层，`timeout_add` 才用 True 续期。
- 每 3 秒的 tick 里 `load_history()` 必须带 mtime 缓存 + O(n) 去重：3000 行时
  原来每轮 80ms（主线程卡顿），现在是 0.02ms。
- 短信在 ANCS 通道里的 app 名是 `💬 <号码>`，正文塞在 summary。如果只按
  `("信息","Messages","短信")` 过滤并丢弃 ANCS 侧，MAP 一滞后就会落成
  `source=app`、`body` 为空，验证码/回复按钮全部消失——必须把这种镜像归一化成
  `source=sms` 并补 `sender`。
- `dbus-monitor` 输出字符串时不转义，正文里的换行会变成一行无缩进的文本。
  解析帧时不能把无缩进行一律当成消息边界（会把 QQ 邮箱、多行群消息整条丢掉），
  要以 `method call time=` 判断新消息，未闭合的 `string "` 持续拼到收尾引号。
- **ANCS 重放**：LE 掉线重连或静默链路恢复时 BlueFerry 会重建 ANCS 订阅，iOS 立刻
  把通知中心里的历史通知重新推一遍（BlueFerry 0.9.1 按设计保留，见上游 #336）。
  重放事件的 UID 属于新会话、libnotify 侧也拿不到 UID，只能按内容判重。采集器在
  `GetStatus().ancs_subscribed` 由 false 变 true 后开 300 秒窗口，窗口内
  `(app,title,body)` 与历史任一条相同就丢弃；窗口外相同内容仍算新通知。
  不做这个窗口，一次重连就会把几百条旧通知按到达时间（重放时刻）写进历史。
- ANCS 本身没有通知原始时间，历史里的 `ts` 是到达时间；重放窗口外的补发
  （例如手机离线期间产生的通知）无法还原原始时间。

## 许可

MIT
