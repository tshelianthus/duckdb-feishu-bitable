# Release Checklist (`v0.1.0` / DuckDB Community Extensions)

本清单记录 `duckdb-feishu-bitable` 从主干合入、打 tag、GitHub Release 到 DuckDB Community Extensions 收录的门禁与操作步骤，与 `.specs/05_TASKS.md` 批次 D 保持一致。

## 1. 仓库公开与分支保护（D-0 / D-0a）

- [x] 仓库已设为 `public`，且无遗留真实凭据（`scripts/check_no_secrets.sh` 通过）。
- [x] `integration-tests` 与 `write-tests` 环境仅限受保护分支（`dev`、`main`）并启用维护者审批；`main` 分支已启用强推与删除保护。

## 2. 本地与匿名构建门禁（D-1 / D-1b / D-1c）

- [x] 匿名检出构建与离线 SQL 测试通过（`make release && make test_release`，需配置 `VCPKG_TOOLCHAIN_PATH`）。
- [x] 源码树之外使用宿主 DuckDB 加载 `feishu_bitable.duckdb_extension` 冒烟通过。

## 3. CI 分布构建与质量检查（D-2 / D-2a / D-2b）

- [x] `.github/workflows/MainDistributionPipeline.yml` 已对齐 DuckDB `v2.0.0`（`extension-ci-tools@v2.0-cyanoptera`）。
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

- [ ] Fork `duckdb/community-extensions` 并从 `main` 开新分支。
- [ ] 仅新增 1 个文件 `extensions/feishu_bitable/description.yml`（内容取自 `docs/community/description.yml`，去掉顶部仓库内部注释）。
- [ ] 本地预检：
  ```sh
  ALL_CHANGED_FILES=extensions/feishu_bitable/description.yml \
    DUCKDB_VERSION=v2.0.0 DUCKDB_LATEST_STABLE=v2.0.0 python3 scripts/build.py && cat env.sh
  ```
- [ ] 提交 PR（标题 `Add feishu_bitable extension`），说明扩展用途、OpenSSL 依赖及排除 `wasm_*` 的原因（WASM 沙箱无原生 TLS 套接字）。

## 8. 收录后验证与后续维护（D-7 / D-7a / D-8）

- [ ] 收录合并并部署后，在干净 DuckDB `v2.0.0` 环境验证：
  ```sql
  INSTALL feishu_bitable FROM community;
  LOAD feishu_bitable;
  SELECT function_name FROM duckdb_functions() WHERE function_name LIKE '%bitable%' ORDER BY 1;
  SELECT install_mode FROM duckdb_extensions() WHERE extension_name = 'feishu_bitable';
  ```
- [ ] 更新 `README.md` 与 `.specs/05_TASKS.md` 为已收录状态，补充 `INSTALL feishu_bitable FROM community;` 说明。
- [ ] 后续发版规则：先更新 `extension.version` → 合入 `main` → 打新 tag → 回填新 SHA 到 `repo.ref` → 再向 `duckdb/community-extensions` 提 PR 触发重建发布。
- [ ] （可选）新增 `duckdb-next-build` 哨兵 job（`duckdb_version: main` / `ci_tools_version: main`，`continue-on-error: true`）提前发现下一版 DuckDB API 变更。
