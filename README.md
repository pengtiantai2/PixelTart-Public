# 像素蛋挞公开配置

这里提供客户端可匿名读取的静态 JSON。像素蛋挞打开时读取配置索引及公告。公开文件包括公告、社群信息、赞赏图和关闭状态的更新配置。

## 发布公告

编辑 `remote/announcement.json`。新的公告使用新的 `announcement.id`，并将 `configVersion` 递增。设置 `enabled` 为 `false` 可以停止展示。公告使用纯文本。一则公告在同一客户端默认展示一次。

客户端入口是 `remote/app-config.json`。公告显示策略为 `first_launch_or_new_announcement`。离线时可以使用缓存，修图工作台可正常打开。更新配置目前关闭。
