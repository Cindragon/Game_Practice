# Mini-Game Compilation

C++17 與 raylib 5.5 寫的三個小遊戲（Snake、Sky Hopper、Block Drop），有桌面版，也用 Emscripten 編譯成網頁版：<https://cindragon.github.io/Game_Practice/>。操作方式與建置細節見 `README.md`。

## 指令

- 桌面版：`cmake -S . -B build`，再執行 `cmake --build build --config Release`（需要 CMake 3.21 以上，會自動下載 raylib）
- 網頁版（在 Emscripten 環境裡）：`emcmake cmake -S . -B build-web -DCMAKE_BUILD_TYPE=Release`，再執行 `cmake --build build-web`
- 網頁版測試：先建好 `build-web/`，再執行 `npm ci`、`npm test`；`npm run test:live` 測試線上版

## 架構

- `main.cpp`、`Menu.*`、`Gameset.*`：進入點、選單與共用部分
- `Snakegame.*`：Snake
- `Doodlejumpgame.*`、`Platform.*`：Sky Hopper
- `Tetrisgame.*`：Block Drop
- `web/shell.html`：網頁外框；`tests/e2e/`：Playwright 測試；`tools/`：產生音效與圖片

## 限制與慣例

- 遊戲對外名稱是 Sky Hopper 和 Block Drop；檔名沿用舊名，畫面和文件不要用回舊名。
- 只使用原創或授權明確的素材，並在 README 註明來源。
- 改動要同時顧到桌面版和網頁版。
- push 到 `main` 會建置、測試，通過後自動部署。
- README 與 commit 訊息用英文。

## 交接規則（所有 AI 工具共用）

- 開工前先讀 `HANDOFF.md`（目前進度），並對照 git 狀態與程式碼；不一致時以實際狀況為準，並修正文件。沒有這個檔案就建立一份。
- 收工或 commit 前更新 `HANDOFF.md`：只留現況，沒驗證過的事項標明「未驗證」。
- 指令、架構或慣例有變時，更新本檔。本檔是共用規範的唯一來源；`CLAUDE.md` 只匯入本檔，並放 Claude 專用的內容。
- 不可寫入密鑰、密碼、Token 或個資。
- 這個 repo 是公開的：`HANDOFF.md` 已列入 `.gitignore`，只留在本機，不要 commit。
