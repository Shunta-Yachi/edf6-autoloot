# EDF6AutoLoot

日本語 | [English](README.en.md)

**地球防衛軍6（PC / Steam 版）**向けの、ミッション中アイテム自動回収プラグインです。  
`EDFModLoader` の `Mods\Plugins` フォルダに配置するだけで利用できます。

## 主な特徴

- ミッション中にドロップした**武器ボックス（緑箱）**と**アーマーボックス（赤箱）**を、距離に関係なく自動で回収します。
- デフォルトでは**回復ボックス（小・大）**を自動回収の対象外としているため、回復アイテムは通常どおり必要なタイミングで近づいて取得できます（INI 設定で変更可能）。
- 回収時の SE・取得表示・オンライン同期にはゲーム標準の処理をそのまま利用します。
- フック箇所が競合しない設計のため、単体動作はもちろん、`Lootmaster.dll`・`Patcher.dll`（`ChangePickupLimits.txt`）・[EDF6HealCap](https://github.com/Shunta-Yachi/edf6-healcap) とも併用できます。

## 動作環境

- 地球防衛軍6（PC / Steam 版）
- `EDFModLoader`（`winmm.dll` / `ModLoader.ini`）導入済み環境

## 導入方法

1. [Releases](https://github.com/Shunta-Yachi/edf6-autoloot/releases) ページから最新版の ZIP ファイルをダウンロードします（ソースからビルドすることも可能です）。
2. ZIP を解凍し、中の `Mods` フォルダを地球防衛軍6のインストールフォルダ直下へ上書き配置します。  
   手動で配置する場合は、以下のファイルを `<EDF6インストールフォルダ>\Mods\Plugins\` にコピーしてください。
   - `EDF6AutoLoot.dll`（必須）
   - `EDF6AutoLoot.ini`（任意・省略時はデフォルト設定で動作）

> `EDF6AutoLoot.ini` は `Mods\Plugins\` に見つからない場合、インストールフォルダ直下もフォールバックとして参照します。

## 動作確認

ゲームを起動すると、地球防衛軍6のインストールフォルダ直下に **`EDF6AutoLoot.log`** が生成されます。  
ログ内に `Hook installed successfully!` および `Initialization succeeded.` が出力されていれば、正常に読み込まれています。

## 設定（`EDF6AutoLoot.ini`）

```ini
[AutoLoot]
Enabled=1
CollectWeapon=1
CollectArmor=1
CollectHealSmall=0
CollectHealBig=0
```

| キー | デフォルト | 説明 |
| :--- | :---: | :--- |
| `Enabled` | `1` | プラグイン全体の有効化（`1`: 有効 / `0`: 無効） |
| `CollectWeapon` | `1` | 武器ボックス（緑箱）の自動回収（`1`: 自動回収 / `0`: 通常取得） |
| `CollectArmor` | `1` | アーマーボックス（赤箱）の自動回収（`1`: 自動回収 / `0`: 通常取得） |
| `CollectHealSmall` | `0` | 回復ボックス小（15%回復）の自動回収（`1`: 自動回収 / `0`: 通常取得） |
| `CollectHealBig` | `0` | 回復ボックス大（30%回復）の自動回収（`1`: 自動回収 / `0`: 通常取得） |

## ソースからのビルド

### 必要環境

- Windows (x64)
- Visual Studio（C++ デスクトップ開発 / MSVC C++17）
- PowerShell

### ビルド手順

```powershell
.\build.ps1
```

ビルドが成功すると `build\EDF6AutoLoot.dll` が生成され、ユニットテスト（`build\test_codecave.exe`）と DLL エクスポート検証（`EML6_Load`）が自動実行されます。

## アンインストール

`Mods\Plugins\EDF6AutoLoot.dll` と `Mods\Plugins\EDF6AutoLoot.ini` を削除してください。

## 注意事項

- オンラインプレイで利用する場合は、ホストおよび参加者全員が同じ MOD 構成を共有するプライベート部屋での使用を推奨します。
- フィールド上の回復ボックス上限もあわせて管理したい場合は、姉妹プラグインの [EDF6HealCap](https://github.com/Shunta-Yachi/edf6-healcap) と併用できます。
- 本プラグインの使用は自己責任でお願いします。

## ライセンス

[MIT License](LICENSE)
