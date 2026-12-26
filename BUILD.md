# ビルド（Windows）

C++20 / raylib 6.2（同梱）/ OpenGL 4.5。

1. [llvm-mingw](https://github.com/mstorsjo/llvm-mingw/releases) の `ucrt-x86_64` 版を取得する（使用した版は 20261215）
2. 中身を `.toolchain/llvm` に置く（`.toolchain/llvm/bin/mingw32-make.exe` がある状態にする。Git 管理外）
3. 次を実行すると `RAINRUNNER.exe` ができる

        mkdir build
        .toolchain\llvm\bin\mingw32-make.exe -j8

文言を追加したら `python tools/chars.py` で `data/chars.txt`（フォントに読み込む文字）を更新する。

| 確認用の起動 | 内容 |
|---|---|
| `--bot <出力先> <開始話> <終了話> <依頼数> [撮影間隔秒]` | 自動操縦で通しプレイ。話は 0〜9。改造段階は開始話で決まるので、クリア確認は `N N 0` で 1 話ずつ行う |
| `--ui <出力先>` | 全メニュー画面を画像にする |
| `--perf <出力ファイル> <話> <幅> <高さ>` | 1 フレームの処理時間（glFinish 込み）を測る |
| `--shots <出力先>` | 通常のループを毎秒撮影する |
| `--trailer <出力先> <番号[,開始秒]> <幅> <高さ>` | トレーラーの 1 ショットを撮る（`.toolchain/ff/ffmpeg.exe` が必要） |

出力先のフォルダーは先に作っておく。ログは `rainrunner.log`、記録は `save.txt`（どちらも exe と同じ場所）。

素材生成は `tools/`（`make_sfx.py` 効果音、`make_music.py` と `pick_music.py` 音楽、`make_textures.py` 画像、`make_trailer.sh` トレーラー）。
