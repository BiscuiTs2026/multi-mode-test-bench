# 2026-12-01 阶段 F1 门禁日志

任务卡：`coordination/tasks/20261201-f1.md`；决策：`coordination/decisions/0006-阶段F1资源冲突收口.md`。

本目录只记录**本树本次构建/测试**的输出，不含上板证据。

| 文件 | 内容 | 结果 |
| --- | --- | --- |
| `configure-off.log` | OFF 构建目录配置（`build-f1-off`） | 成功 |
| `build-off.log` | OFF 交叉编译 | FLASH 43024 B（65.65%），RAM 6816 B（33.28%） |
| `configure-on.log` | ON 构建目录配置（`build-f1-on`，`PM_ENABLE_SONAR=ON`） | 成功 |
| `build-on.log` | ON 交叉编译 | FLASH 43888 B（66.97%），RAM 6832 B（33.36%） |
| `configure-host.log` / `build-host.log` / `host-tests.log` | 主机单测（`build-f1-host`） | 266 checks，0 failure |
| `layering.log` | 分层检查 `--glue-max-lines 86` | 0 ERROR / 4 WARN |

复现命令（PowerShell，仓库根）：

```powershell
cmake -S . -B build-f1-off -G Ninja `
      -DCMAKE_TOOLCHAIN_FILE="$PWD/cmake/arm-gcc-toolchain.cmake" `
      -DTOOLCHAIN_ROOT="C:/Users/CHforeve/.local/toolchain/gcc/bin"
cmake --build build-f1-off

cmake -S . -B build-f1-on -G Ninja `
      -DCMAKE_TOOLCHAIN_FILE="$PWD/cmake/arm-gcc-toolchain.cmake" `
      -DTOOLCHAIN_ROOT="C:/Users/CHforeve/.local/toolchain/gcc/bin" `
      -DPM_ENABLE_SONAR=ON
cmake --build build-f1-on

cmake -S tests/host -B build-f1-host
cmake --build build-f1-host --config Debug
.\build-f1-host\Debug\pm_host_tests.exe

python tools/check_layering.py . --glue-max-lines 86
```

模型仓（`peripheral-model/work`，v0.10.0）本次门禁：

- `build-host-f1`：794 checks，0 failure；
- `build-arm`：FLASH 29168 B（44.51%），RAM 3376 B（16.48%）；
- `check_layering.py`：0 ERROR / 20 WARN。

未验证：以上改动均未上板；本机无 `STM32_Programmer_CLI`，烧录未执行。

## 推送（2026-12-01）

系统代理读自 `HKCU\...\Internet Settings`：`ProxyEnable=1`、`ProxyServer=127.0.0.1:10808`；两个仓库均设
`http.proxy` / `https.proxy` 为 `http://127.0.0.1:10808`，用 https 推送。`git ls-remote` 核对：

| 仓库 | ref | 远端哈希 | 本地哈希 |
| --- | --- | --- | --- |
| multi-mode-test-bench | `refs/heads/main` | `ae661d5f6c6cfb93ba3f1cc5a51e69a648a2bd7c` | 同左 |
| stm32-peripheral-model | `refs/heads/main` | `24839b97915029cd28f5788ce5a54e65da37f8bc` | 同左 |
| stm32-peripheral-model | `refs/tags/v0.10.0` | `24839b97915029cd28f5788ce5a54e65da37f8bc` | 同左 |

应用仓首次推送被拒（远端只有一个 `Initial commit`），用 `git merge --allow-unrelated-histories`
并入并保留本树 README 后推送成功；未使用 force push。
