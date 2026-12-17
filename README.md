# EDF6AutoLoot

日本語 | [English](README.en.md)

地球防衛軍6（PC / Steam版）用の **ミッション中アイテム自動回収プラグイン** です。  
`EDFModLoader` の `Mods\Plugins` フォルダに配置するだけで動作します。

## 機能

- ミッション中、ドロップした **武器ボックス（緑箱）** と **アーマーボックス（赤箱）** を距離無関係で自動的に回収します。
- デフォルトでは **回復ボックス（小・大）** を自動回収せず、通常どおり近づいたときだけ取得します（INIで変更可能）。
- 回収時のSE・取得表示・オンライン同期はゲーム標準の処理をそのまま使用します。
- 既存の `Lootmaster.dll` や `Patcher.dll`（`ChangePickupLimits.txt`）、`EDF6HealCap.dll` とはフック箇所が競合しないため、**併用・単体動作のどちらでも問題なく動作**します。

## 前提環境

- 地球防衛軍6（PC / Steam版）
- `EDFModLoader`（`winmm.dll` / `ModLoader.ini`）導入済み環境

## 導入方法

1. **Releases** ページから最新版の ZIP をダウンロードし、解凍します（またはソースからビルドします）。
2. 以下の2ファイルを EDF 6 の `Mods\Plugins` フォルダへコピーします。
   - `EDF6AutoLoot.dll`（必須）
   - `EDF6AutoLoot.ini`（任意・省略時はデフォルト動作）
   - コピー先: `<EDF6インストールフォルダ>\Mods\Plugins\`

> `EDF6AutoLoot.ini` は `Mods\Plugins\` に見つからない場合、EDF 6 インストールフォルダ直下もフォールバックとして参照します。

## 動作確認

ゲーム起動後、EDF 6 インストールフォルダ直下に **`EDF6AutoLoot.log`** が生成されます。  
ログ内に `Hook installed successfully!` および `Initialization succeeded.` と記録されていれば正常に適用されています。

## 設定のカスタマイズ (`EDF6AutoLoot.ini`)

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
| `Enabled` | `1` | MOD全体の有効 (`1`) / 無効 (`0`) |
| `CollectWeapon` | `1` | 武器ボックス（緑箱）を自動回収 (`1` = 有効 / `0` = 通常取得) |
| `CollectArmor` | `1` | アーマーボックス（赤箱）を自動回収 (`1` = 有効 / `0` = 通常取得) |
| `CollectHealSmall` | `0` | 回復ボックス小（白箱・15%回復）を自動回収 (`1` = 有効 / `0` = 通常取得) |
| `CollectHealBig` | `0` | 回復ボックス大（白箱・30%回復）を自動回収 (`1` = 有効 / `0` = 通常取得) |

## ソースからのビルド

### 必要環境
- Windows (x64)
- Visual Studio（C++ デスクトップ開発 / MSVC C++17）
- PowerShell

### ビルド手順

```powershell
.\build.ps1
```

ビルドが成功すると `build\EDF6AutoLoot.dll` が生成され、ユニットテスト（`build\test_codecave.exe`）および DLL エクスポート検証（`EML6_Load`）が自動実行されます。

## 削除（アンインストール）

`Mods\Plugins\EDF6AutoLoot.dll`（と `EDF6AutoLoot.ini`）を削除するだけで元に戻ります。

## 注意事項

- オンラインプレイで使用する場合は、ホスト・参加者全員が同じMOD構成のプライベート部屋での利用を推奨します。
- 回復ボックスのフィールド上限管理も行いたい場合は、姉妹MODの `EDF6HealCap` との併用が可能です。

## ライセンス

[MIT License](LICENSE)
