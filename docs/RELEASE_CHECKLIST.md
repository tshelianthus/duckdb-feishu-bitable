# Release Checklist (`v0.1.0` / DuckDB Community Extensions)

本清单记录 `duckdb-feishu-bitable` 从主干合入、打 tag、GitHub Release 到 DuckDB Community Extensions 收录的门禁与操作步骤，与 `.specs/05_TASKS.md` 批次 D 保持一致。

## 1. 仓库公开与分支保护（D-0 / D-0a）

- [x] 仓库已设为 `public`，且无遗留真实凭据（`scripts/check_no_secrets.sh` 通过）。
- [x] `integration-tests` 与 `write-tests` 环境仅限受保护分支（`dev`、`main`）并启用维护者审批；`main` 分支已启用强推与删除保护。

## 2. 本地与匿名构建门禁（D-1 / D-1b / D-1c）

- [x] 匿名检出构建与离线 SQL 测试通过（`make release && make test_release`，需配置 `VCPKG_TOOLCHAIN_PATH`）。
- [x] 源码树之外使用宿主 DuckDB 加载 `feishu_bitable.duckdb_extension` 冒烟通过。

## 3. CI 分布构建与质量检查（D-2 / D-2a / D-2b）

- [x] `.github/workflows/MainDistributionPipeline.yml` 已对齐 DuckDB `v2.0.0`（`extension-ci-tools@v2.0-cyanoptera`）；2026-12-25 起分发构建按 `v2.0.0`、`v2.0.1` 版本矩阵分别构建测试，代码质量检查仍以 `v2.0.0` 为准。
- [x] `unit-tests`、`duckdb-stable-build`（含 `linux_amd64`、`windows_amd64`、`windows_amd64_mingw`、`osx_arm64` 等；排除 `wasm_mvp;wasm_eh;wasm_threads`）与 `code-quality-check`（`format;tidy`）均已在 PR #7 上全绿通过。
- [x] `main` 与 `v*` tag 的 `push` 触发器已配置。

## 4. 代码质量与 Tidy 权威判定点

`clang-tidy` / `clang-format` 的权威判定点在 CI 的 `Code Quality Check` job（`format;tidy`），不要求本地另行配置与 CI 完全一致的 LLVM 工具链版本。

## 5. 合入 `main` 与版本 Tag（D-3 / D-4 / D-4a）

- [x] `dev` 已通过 PR #7 合入 `main`（`82dc8a8081fd19e457b3c6d9462a6f8a45f251b2`）。
- [x] 已在 `main` 顶点打 annotated tag `v0.1.0` 并推送至 `origin`。
- [x] 已基于 tag `v0.1.0` 创建 GitHub Release：https://github.com/tshelianthus/duckdb-feishu-bitable/releases/tag/v0.1.0
- [x] 确认 `v0.1.0` 指向 SHA（`82dc8a8081fd19e457b3c6d9462a6f8a45f251b2`）上的 `MainDistributionPipeline.yml` 构建与质量检查全绿（run `49705297810`：unit、format、tidy、全部平台二进制均通过）。
  - 该 run 中 `Online SQL Tests / Check online test credentials` 失败，原因是 `integration-tests` 环境的部署分支仅限 `dev`、`main`，tag ref 被环境保护规则拒绝；与代码无关，**不要**为此移动或重打 tag。
  - 已修复：`SQLTests.yml` 在 tag ref 上不再绑定 `integration-tests`，改为告警并跳过在线测试（在线测试已在 `main` / `dev` 上覆盖）。
  - 社区收录以 `duckdb/community-extensions` 按 `repo.ref` 重新构建的结果为准，本仓库 tag 上的在线测试状态不是收录门禁。

## 6. 回填社区描述符 `repo.ref`（D-5）

- [x] 已将 `v0.1.0^{commit}` 完整 40 位 SHA（`82dc8a8081fd19e457b3c6d9462a6f8a45f251b2`）填入 `docs/community/description.yml`。
- [x] 将本更新合入 `main`（PR #8，`3d17f71`；**不要**重新打或移动 `v0.1.0` tag；描述符本身不参与扩展二进制构建）。

## 7. 向 `duckdb/community-extensions` 提交收录 PR（D-6）

- [x] 社区 PR `#4002`、`#4013` 已于 2026-12-21 合并；远端描述符为 `0.1.0`，`repo.ref` 与 GitHub Release 一致。
- 后续更新描述符时，本地预检：
  ```sh
  ALL_CHANGED_FILES=extensions/feishu_bitable/description.yml \
    DUCKDB_VERSION=v2.0.0 DUCKDB_LATEST_STABLE=v2.0.0 python3 scripts/build.py && cat env.sh
  ```

## 8. 验证社区安装（D-7 / D-7a / D-8）

- [x] 在干净的官方 DuckDB `v2.0.1` Linux x86_64 CLI 验证社区包：安装、加载、来源 `community`、安装模式 `REPOSITORY`、六个相关 catalog 名称均符合预期。同平台 `v2.0.0` 社区 URL 返回 404，不算已发布组合。
  ```sql
  INSTALL feishu_bitable FROM community;
  LOAD feishu_bitable;
  SELECT function_name FROM duckdb_functions() WHERE function_name LIKE '%bitable%' ORDER BY 1;
  SELECT install_mode FROM duckdb_extensions() WHERE extension_name = 'feishu_bitable';
  ```
- [x] 2026-12-29 查询社区下载端点。在 Linux x86_64、Linux ARM64、macOS ARM64、Windows x86_64 和 Windows MinGW 上，
  DuckDB `v2.0.1` 均返回 HTTP 200，`v1.5.5`、`v1.5.6` 和 `v2.0.0` 均返回 HTTP 404。
  官方 `v2.0.1` Linux x86_64 和 Linux ARM64 CLI 均通过社区安装和加载。ARM64 在 QEMU 中运行。
  [社区下载端点示例](https://community-extensions.duckdb.org/v2.0.1/linux_amd64/feishu_bitable.duckdb_extension.gz)
- [x] 更新 `README.md` 与 `.specs/05_TASKS.md` 为已收录状态，补充社区安装命令和实际覆盖范围。
- [ ] 后续发版规则：先更新 `extension.version` → 合入 `main` → 打新 tag → 回填新 SHA 到 `repo.ref` → 再向 `duckdb/community-extensions` 提 PR 触发重建发布。
- [ ] （可选）新增 `duckdb-next-build` 哨兵 job（`duckdb_version: main` / `ci_tools_version: main`，`continue-on-error: true`）提前发现下一版 DuckDB API 变更。

## 9. `dev` 源码兼容验证

分别记录社区包、GitHub Release 资产和 `dev` 源码产物的验证结果。

GitHub Actions 为 DuckDB `v1.5.5`、`v1.5.6`、`v2.0.0` 和 `v2.0.1` 各构建五个平台。产物名格式为
`feishu_bitable-<version>-extension-<arch>`。本地复验时，为每个 DuckDB 版本使用对应的源码、
宿主程序和独立构建目录。
[分发 workflow](../.github/workflows/MainDistributionPipeline.yml)

- [ ] 在对应官方构建环境中构建 Release 产物，并运行离线 SQL 测试及独立宿主 `LOAD` 冒烟；逐平台记录 DuckDB 版本、构建方式和结果。Linux x86_64 本地系统 OpenSSL 构建不能替代官方分发工具链，也不能证明 ARM64、macOS 或 Windows 兼容。
- 2026-12-24 本地记录：`make test_unit` 通过（205 用例 / 3584 断言）；已有 Debug runner 的离线 SQL 测试通过（12 用例 / 247 断言，4 个在线用例未注入凭据）。`v2.0.1` 源码用 `EXTENSION_STATIC_BUILD=OFF` 可编译，但官方 CLI 加载时出现 `duckdb::SimpleFunction` 的 RTTI 符号未定义；该产物不算通过，需用项目默认静态链接配置完成复验。
- [x] 2026-12-25 Linux x86_64 本地 Release 复验（`dev` `9ab351b`，GCC 15.2、CMake 3.31.8、Ninja，`EXTENSION_STATIC_BUILD=1`，系统 OpenSSL 3.5.5）：

  | DuckDB | 源码 / 构建目录 | 离线 SQL | 官方 CLI `LOAD` 冒烟 |
  | :--- | :--- | :--- | :--- |
  | `v2.0.0` | 子模块 `d54cbbe3df` / `build/release`，`OVERRIDE_GIT_DESCRIBE=v2.0.0` | 通过（12 用例 / 247 断言，4 个在线用例跳过） | 通过 |
  | `v2.0.1` | 独立检出 `8d78114e90` / `build/compat-v2.0.1`，`OVERRIDE_GIT_DESCRIBE=v2.0.1` | 通过（同上） | 通过 |

  冒烟在空 `HOME` 中以 `-unsigned` 加载本地产物，检查 `version()`、六个函数名、`loaded = true`、`feishu` Secret 类型，以及 `COPY ... (FORMAT feishu_bitable)` 在缺 `table_id` 时于发请求前报错。`make test_unit` 同日通过（205 用例 / 3584 断言）。
  - 上一条 `v2.0.1` RTTI 失败由 `EXTENSION_STATIC_BUILD=OFF` 引起；按默认静态配置构建后不再出现。
  - 不设 `OVERRIDE_GIT_DESCRIBE` 时，子模块构建产物的版本标记为 commit 短 SHA，官方 CLI 会拒绝加载；本地给官方宿主冒烟时必须显式设置为对应 tag。
  - 产物按 DuckDB 版本锁定：`v2.0.1` CLI 加载 `v2.0.0` 产物会被拒绝，属预期行为。
  - 本机无 `libssl-dev`：头文件取自同版本 `libssl-dev` 包解压目录，通过 `EXT_FLAGS` 传入 `OPENSSL_INCLUDE_DIR` / `OPENSSL_SSL_LIBRARY` / `OPENSSL_CRYPTO_LIBRARY`。
- [x] 2026-12-25 本地重放 CI（`dev` `9ab351b`，干净副本，`extension-ci-tools` 用 workflow 引用的 `v2.0-cyanoptera` `e97b2bf`，非本仓库子模块 `b8d325c`）：

  | Job | 方式 | 结果 |
  | :--- | :--- | :--- |
  | Unit Tests | `scripts/check_no_secrets.sh` + `make test_unit` | 通过（205 用例 / 3584 断言） |
  | Unit Tests（ASan/UBSan） | 与 `UnitTests.yml` 同参数 | 通过 |
  | `linux_amd64` × `v2.0.0` | `ci_phase.py` 依次跑 checkout/setup/build/test，`duckdb/linux_amd64` 镜像（manylinux_2_28）+ vcpkg `cd61e1e2` + 官方预构建 `libduckdb_static.a` | 构建通过；`make test_release` 12 通过 / 4 在线跳过；OpenSSL 静态链入；官方 `v2.0.0` CLI 冒烟通过 |
  | `linux_amd64` × `v2.0.1` | 同上，`DUCKDB_VERSION=v2.0.1` | 同上；官方 `v2.0.1` CLI 冒烟通过 |
  | Format Check | ubuntu:24.04 容器，clang-format 11.0.1，`make format-check` | 通过 |
  | Tidy Check | ubuntu:24.04 容器，clang-tidy 18.1.3，`make tidy-check` | 通过（40 个文件，0 警告） |

  本地重放与 GitHub 的差异仅限网络：AlmaLinux / EPEL / Ubuntu / PyPI 软件源换为国内镜像，容器经宿主代理联网；包名、版本与构建命令未改。Online SQL Tests 需受保护凭据，本地未跑。
- [x] 官方 GitHub Actions 分发矩阵（`dev` `1689bda`）：DuckDB `v2.0.0` 和 `v2.0.1` 各自通过 `linux_amd64`、`linux_arm64`、`osx_arm64`、`windows_amd64` 和 `windows_amd64_mingw` 的构建与测试，十个产物均已上传到 Actions。Unit、ASan/UBSan、Format 和 Tidy 均通过。受保护的在线 SQL 测试等待 `integration-tests` 环境审批。见 [GitHub Actions run 51877955697](https://github.com/tshelianthus/duckdb-feishu-bitable/actions/runs/51877955697)。
- CentOS 不单列为当前发布门禁；有实际部署需求时再验证具体发行版和架构。

### 四版本复验（D-9）

验证提交为 `aadd727`。以下结果来自 Linux x86_64。每个版本都用对应的官方 CLI 加载独立构建的扩展。

| DuckDB | 离线 SQL |
| --- | --- |
| `v1.5.5` | 145 项检查通过 |
| `v1.5.6` | 145 项检查通过 |
| `v2.0.0` | `make debug` 和 `make test_debug` 通过。12 个离线用例通过，4 个在线用例跳过 |
| `v2.0.1` | 12 个离线用例通过，4 个在线用例跳过 |

Linux ARM64 的两个 1.5 版本使用 GitHub Actions 上传的扩展和对应的官方 ARM64 CLI。
在 QEMU 中验证加载，并通过 CLI 各重跑 145 项离线 SQL 检查。上游分发工作流已通过这两个组合的构建。

两个 1.5 版本的 macOS ARM64 作业首次未分配 runner。单独重跑时检出 `aadd727`，
每个版本均通过构建和 12 个离线 SQLLogicTest。四个版本的全部五个平台（Linux x86_64、Linux ARM64、macOS ARM64、Windows MSVC 与 Windows MinGW，共 20 个组合）已在 `aadd727` 全部通过构建与离线测试（其中 `v1.5.5` Windows MinGW 在 run `52439772526` 用时 42m4s 通过）。

[四版本 GitHub Actions 复验](https://github.com/tshelianthus/duckdb-feishu-bitable/actions/runs/52439772526) · [macOS ARM64 复验](https://github.com/tshelianthus/duckdb-feishu-bitable/actions/runs/52443057246)
