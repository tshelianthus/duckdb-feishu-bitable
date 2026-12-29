# duckdb-feishu-bitable

用 DuckDB SQL 查询飞书多维表格或 Lark Base。用 `COPY` 向已有数据表追加记录。

## 快速上手

### 1. 安装与加载

```sql
INSTALL feishu_bitable FROM community;
LOAD feishu_bitable;
```

**源码兼容性**。`dev` 源码已通过 DuckDB `v1.5.5`、`v1.5.6`、`v2.0.0` 和 `v2.0.1` 在 Linux x86_64、
Linux ARM64、macOS ARM64、Windows x86_64（MSVC）和 Windows MinGW 全部 20 个版本与平台组合的构建与离线测试。
已发布的 `v0.1.0` 仅适配 DuckDB `v2.0.x`，与 `1.5.x` 不兼容；`1.5.5` / `1.5.6` 目前需从源码构建或使用对应的构建产物。
[GitHub Actions 2.0 验证记录](https://github.com/tshelianthus/duckdb-feishu-bitable/actions/runs/51877955697) ·
[四版本复验记录](https://github.com/tshelianthus/duckdb-feishu-bitable/actions/runs/52439772526) ·
[1.5 macOS 复验](https://github.com/tshelianthus/duckdb-feishu-bitable/actions/runs/52443057246)

**社区安装**。DuckDB `v2.0.1` 的社区下载端点在上述五个平台均返回 HTTP 200。
Linux x86_64 和 Linux ARM64 已验证安装和加载。`v1.5.5`、`v1.5.6` 和 `v2.0.0` 在同一组平台的端点均返回 HTTP 404。
若社区仓库没有对应的安装包，可使用与 DuckDB 版本和平台匹配的 GitHub Release 资产，或从源码构建。
[社区安装验证记录](docs/RELEASE_CHECKLIST.md#8-验证社区安装d-7--d-7a--d-8) ·
[GitHub Release](https://github.com/tshelianthus/duckdb-feishu-bitable/releases/tag/v0.1.0)

### 2. 配置访问凭据

使用目标表所在平台的自建应用凭据。扩展用 `APP_ID` 和 `APP_SECRET` 换取租户访问令牌。

```sql
CREATE SECRET company_feishu (
    TYPE feishu,
    APP_ID '<your_app_id>',
    APP_SECRET '<your_app_secret>'
);
```

也可以使用有权访问目标表的用户访问令牌。

```sql
CREATE SECRET user_feishu (
    TYPE feishu,
    USER_ACCESS_TOKEN '<your_user_access_token>'
);
```

每个 Secret 选择一种凭据。两种都填时，扩展只使用 `USER_ACCESS_TOKEN`。
`duckdb_secrets()` 会隐藏 `APP_SECRET` 和 `USER_ACCESS_TOKEN` 的明文。

### 3. 查询一张表

从浏览器复制完整链接，保留 `table` 参数以指定数据表。省略表 ID 时，查询读取第一张表。

```sql
SELECT *
FROM read_bitable(
    'https://<tenant>.feishu.cn/base/<app_token>?table=<table_id>',
    secret = 'company_feishu'
)
LIMIT 10;
```

### Lark 用户

在 Lark 开放平台创建应用，使用它的凭据配置 `TYPE feishu` Secret。将上面的链接换成
`https://<tenant>.larksuite.com/base/<app_token>?table=<table_id>`。
读取和 `COPY` 都会根据完整链接选择 Lark API 和鉴权站点 `open.larksuite.com`。
确保应用有权访问目标 Base，并已开通相应的读取或写入权限。
[Lark Base 开发文档](https://open.larksuite.com/document/uAjLw4CM/ukTMukTMukTM/bitable/notification)

仅传 `app_token` 时，扩展使用国内飞书 API。`feishu_bitable_scan`、
`feishu_bitable_tables` 和 `feishu_bitable_fields` 也使用国内飞书 API。
Lark 链接的路由已核对 `v0.1.0` 源码，Lark 租户读写尚未做在线验收。
[URL 路由源码](https://github.com/tshelianthus/duckdb-feishu-bitable/blob/v0.1.0/src/bitable/url_parser.cpp)

### 4. 查看表和字段（国内飞书）

```sql
-- 查看指定多维表格中的数据表
SELECT *
FROM feishu_bitable_tables('app_token', SECRET = 'company_feishu');

-- 查看指定数据表的字段定义
SELECT *
FROM feishu_bitable_fields('app_token', 'table_id', SECRET = 'company_feishu', VIEW_ID = 'vew345678');
```

* `feishu_bitable_tables` 返回：`table_id`、`name`、`revision`；命名参数：`SECRET`。
* `feishu_bitable_fields` 返回：`field_id`、`field_name`、`type_id`、`type_name`、`is_primary`、
  `description`、`property_json`；命名参数：`SECRET`、`VIEW_ID`。

### 5. 查询并导出数据

```sql
-- 基础查询
SELECT customer_name, amount, created_at
FROM feishu_bitable_scan('app_token', 'table_id', SECRET = 'company_feishu')
WHERE amount >= 1000
LIMIT 50;

-- 关联本地数据后直接导出为 Parquet
COPY (
    SELECT remote.customer_name, local.city, remote.amount
    FROM feishu_bitable_scan('app_token', 'table_id', SECRET = 'company_feishu') AS remote
    LEFT JOIN read_parquet('city_mapping.parquet') AS local
      ON remote.city_id = local.id
) TO 'export.parquet' (FORMAT PARQUET, COMPRESSION ZSTD);
```

### 6. 向已有表追加记录

请指定目标表，并让源查询的列名与目标表的字段名一致。

```sql
COPY (
    SELECT
        'example'::VARCHAR AS "名称",
        42.5::DOUBLE AS "金额",
        true::BOOLEAN AS "已确认"
) TO '<app_token>' (
    FORMAT feishu_bitable,
    table_id '<table_id>',
    secret 'company_feishu',
    batch_size 500
);
```

也可以使用带 `table` 参数的完整链接作为目标。同时指定 `table_id` 时，以它为准。每批写入 1 至 500 行。

**可以写入的列**：文本类、数字类、复选框、日期时间、单选、多选、人员、单向/双向关联。
人员列用 `LIST(VARCHAR)`，扩展会编成 `[{"id":"..."}]`；默认按 `open_id` 解释，也可在
`COPY` 选项里写 `user_id_type 'union_id'` 或 `'user_id'`。关联列同样用 `LIST(VARCHAR)`，
元素是目标行的 `record_id`。

写入公式、创建或修改时间、创建人、修改人、自动编号、附件、地理位置或群组字段时，扩展会报错。

写回需要编辑权限：应用或授权用户必须持有「查看、评论、编辑和管理多维表格」（常见 scope 为 `bitable:app`），并且是该 Base 的协作者；**仅有读取权限不能写入**（依据 `.specs/06_WRITEBACK_RESEARCH.md` §1.1 与 `.specs/03_API_CONTRACT.md` §8）。E-2.6 只实测了应用身份；用户身份沿用官方权限表，本轮未复测。

后续批次失败时，已成功写入的记录会保留。
读超时、断连、5xx 或无法验证响应时，扩展不会自动重放该批次，以免重复创建记录；错误会给出已确认的批次/行数
和结果未知的行区间。重跑前先核对远端实际状态，例如：

```sql
SELECT count(*)
FROM read_feishu_bitable('<app_token>', table_id => '<table_id>');
```

---

## 表函数接口

### `read_feishu_bitable` / `read_bitable`

两个函数的参数和行为相同。

```sql
-- 直接粘贴浏览器地址栏 URL：自动解析 app_token / table / view
SELECT * FROM read_feishu_bitable(
    'https://example.feishu.cn/base/bascn123456?table=tbl789012&view=vew345678'
);

-- 仅给出 Base URL 或 app_token：自动回退到该多维表格的第一张数据表
SELECT * FROM read_bitable('https://example.feishu.cn/base/bascn123456');
SELECT * FROM read_bitable('bascn123456');

-- 兼容双位置入参，并支持全部可选命名参数
SELECT * FROM read_feishu_bitable(
    'bascn123456',
    'tbl789012',
    SECRET = 'company_feishu',
    VIEW_ID = 'vew345678',
    SCHEMA_MODE = 'typed',
    PAGE_SIZE = 500,
    INCLUDE_SYSTEM_COLUMNS = true
);
```

显式命名参数优先级高于 URL 中的查询参数：

```sql
-- 实际扫描 tblNew，URL 中的 tblOld 被覆盖；view 仍沿用 URL 中的 vewOld
SELECT * FROM read_feishu_bitable(
    'https://example.feishu.cn/base/bascn123456?table=tblOld&view=vewOld',
    table_id := 'tblNew'
);
```

### 替换扫描：`FROM 'https://...'`

飞书 / Lark 多维表格 URL 可以像本地 CSV、Parquet 文件一样直接出现在 `FROM` 子句中，
扩展会在绑定阶段透明重写为 `read_feishu_bitable('<url>')`：

```sql
SELECT * FROM 'https://example.feishu.cn/base/bascn123456?table=tbl789012';
SELECT * FROM 'https://example.larksuite.com/base/bascn123456';  -- 回退首表
```

拦截范围限定为 `*.feishu.cn` 与 `*.larksuite.com` 域名下的 `/base/`、`/wiki/` 路径，
其余表名与文件格式完全交还 DuckDB 原生处理。Lark URL 使用 Lark API 区域；Wiki URL
会先解析 Wiki 节点的底层 Bitable `obj_token`，再读取对应 Base。

### `feishu_bitable_scan`（国内飞书）

```sql
SELECT * FROM feishu_bitable_scan(
    'app_token',
    'table_id',
    SECRET = 'company_feishu',
    VIEW_ID = 'vew345678',         -- 可选：限定视图
    SCHEMA_MODE = 'typed',         -- 可选：'typed' (默认) 或 'json'
    PAGE_SIZE = 500,               -- 可选：每页获取数量，取值 1–500
    INCLUDE_SYSTEM_COLUMNS = true  -- 可选：追加 record_id / created_time / updated_time 列
);
```

该接口要求显式传入 `app_token` 与 `table_id` 双位置入参，不做 URL 解析、不触发首表回退，
也不注册 `TABLE_ID` 命名参数（`table_id` 只作为第二个位置入参）。

### 命名参数一览

`read_feishu_bitable` / `read_bitable` / `feishu_bitable_scan` 共享以下命名参数：

| 参数 | 类型 | 默认值 | 说明 |
| --- | --- | --- | --- |
| `SECRET` | `VARCHAR` | 自动选择 DuckDB Secret Manager 匹配的 `TYPE feishu` Secret | 指定 Secret 名称 |
| `VIEW_ID` | `VARCHAR` | 无 | 限定视图 |
| `SCHEMA_MODE` | `VARCHAR` | `'typed'` | `'typed'` 或 `'json'` |
| `PAGE_SIZE` | `INTEGER` | `500` | 每页记录数，1–500 |
| `INCLUDE_SYSTEM_COLUMNS` | `BOOLEAN` | `false` | 追加 `record_id`、`created_time`、`updated_time` |

`read_feishu_bitable` / `read_bitable` 另有 `TABLE_ID`（`VARCHAR`）。
命名参数大小写不敏感，`NAME = 'value'` 与 `NAME := 'value'` 两种写法等价。
`table` 是 DuckDB 解析器保留字，因此参数名取 `table_id` 而非 `table`。

---

## 字段类型和查询限制

### 字段类型

| 飞书字段类型 | DuckDB 类型 (Typed Mode) |
| --- | --- |
| 文本、电话、超链接、条码、邮箱、自动编号、单选 | `VARCHAR` |
| 数字、货币、进度、评分 | `DOUBLE` |
| 复选框 | `BOOLEAN` |
| 日期时间、创建时间、最后更新时间 | `TIMESTAMP`（毫秒时间戳转为微秒） |
| 多选 | `VARCHAR[]` |
| 人员、附件、单向关联、双向关联、地理位置、群组、创建人、修改人、公式 | `JSON` |
| 未知 / 无法识别类型 | `JSON` |

`SCHEMA_MODE = 'json'` 时所有列统一返回 `JSON`，用于动态 Schema 与深层嵌套字段。
记录中缺失的字段一律以 SQL `NULL` 输出。

### 查询限制

扩展逐页请求记录。DuckDB 取得 `LIMIT` 所需的行数后，扩展停止请求后续页。

谓词下推仅覆盖已验证的扁平子集。SQL `ORDER BY` 只对 Typed 模式的文本、数字、日期列下推（默认空值在最后，且不能带 `VIEW_ID`）；其他类型、`NULLS FIRST` 和带 `VIEW_ID` 的排序仍在 DuckDB 本地执行。日期字段只下推可编码为官方 `ExactDate` 的
`=` / `>` / `<`，相对日期与日期 `!=` / `>=` / `<=`、空值、`IN`、`LIKE`、嵌套 AND/OR、
复合字段及带 `VIEW_ID` 的查询仍走 GET list + 本地过滤。

人员与关联已经可以写；我们只在真实环境里验过匹配的 `open_id` 和合法关联 `record_id`，
`union_id` / 雇员 `user_id` 还没有成功样本。读附件时 JSON 里已有 `file_token` 等元数据，
但扩展不代下文件；需要文件本体时请自行拿 `file_token` 调飞书下载接口。

---

## 本地构建

需要先配置 [vcpkg](https://vcpkg.io/)（本扩展依赖 OpenSSL）：

```shell
git clone https://github.com/Microsoft/vcpkg.git
./vcpkg/bootstrap-vcpkg.sh
export VCPKG_TOOLCHAIN_PATH=`pwd`/vcpkg/scripts/buildsystems/vcpkg.cmake
```

初始化子模块并运行构建和测试。

```sh
git submodule update --init --recursive
GEN=ninja make          # 构建
make test               # 运行 SQL 测试（SQLLogicTest）
make test_unit          # 运行单元测试（Catch2，独立构建，无需完整 DuckDB）
make test_all           # 两者一并运行
```

`test/sql/integration_*.test` 为对接真实飞书应用的端到端测试，默认跳过；本地导出
`FEISHU_TEST_APP_ID`、`FEISHU_TEST_APP_SECRET`、`FEISHU_TEST_APP_TOKEN`、`FEISHU_TEST_URL`
后自动纳入执行，也可在受保护环境运行 `make test_sql_online_debug`。集成测试使用模式 A，
自建应用需开通 `bitable:app:readonly` / `bitable:app` / `base:table:read` 任一权限；模式 B
的短时效 `USER_ACCESS_TOKEN` 仅用于人工探查。变量约定与分层测试说明见
[`.specs/04_TESTING_SPEC.md`](.specs/04_TESTING_SPEC.md)。

产物：

* `./build/release/duckdb` — 已预加载本扩展的 DuckDB shell
* `./build/release/extension/feishu_bitable/feishu_bitable.duckdb_extension`

---

## 版本与构建记录

扩展已收录到 DuckDB 社区仓库。项目 Release `v0.1.0` 提供面向 DuckDB `v2.0.0` 的预编译资产。
安装包须与 DuckDB 版本和平台匹配。源码构建与社区包的验收记录见发布检查表。
[GitHub Release](https://github.com/tshelianthus/duckdb-feishu-bitable/releases/tag/v0.1.0) · [发布检查表](docs/RELEASE_CHECKLIST.md)

## 许可证

[MIT License](LICENSE)
