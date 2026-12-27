# v1.5 layout note

<details>
<summary>简体中文</summary>

v1.5 重做界面时，黄金比 φ≈1.618 只用于能改善阅读和平衡的地方。

- 侧栏或面板与主要内容的默认分割约为 38.2% / 61.8%。用户仍可拖动分割条。
- 对话框和主窗口的默认外形可以接近 φ:1，但已保存的窗口位置优先。
- 间距和字号从基准 8px 推出：`round(8 × φ^n)`，再按当前 DPI 换成设备像素。例如约 8、13、21、34。
- 图标和按钮尺寸使用同一套阶梯，不另做一套任意尺寸。
- 控件面板与视频区的默认比例可以参考 φ，但视频画面保持 16:9。窗口变宽时，多出的空间给面板或留白，不把画面拉成别的比例。
- 若黄金比会让点击目标过小、文字被裁切，或破坏 16:9，就不用它。

</details>

<details>
<summary>日本語</summary>

v1.5 で UI を作り直すとき、黄金比 φ≈1.618 は読みやすさと釣り合いを良くするところだけに使います。

- サイドバーまたはパネルと本文の既定分割は、およそ 38.2% / 61.8% です。分割位置は引き続きドラッグできます。
- ダイアログとメインウィンドウの既定の形は φ:1 に近づけてよいですが、保存済みの位置を優先します。
- 余白と文字サイズは基準 8px から作ります。`round(8 × φ^n)` を、現在の DPI のデバイスピクセルに直します。目安は 8、13、21、34 です。
- アイコンとボタンの大きさも同じ段階を使い、別の任意サイズは増やしません。
- 操作パネルと映像領域の既定比率は φ を参考にしてよいですが、映像は 16:9 のままです。ウィンドウが広くなった分はパネルか余白に回し、映像を別の比率に引き伸ばしません。
- 黄金比によってクリック領域が小さくなる、文字が切れる、16:9 が崩れる場合は使いません。

</details>

<details>
<summary>English</summary>

When v1.5 redesigns the UI, the golden ratio φ ≈ 1.618 is used only where it improves readability and balance.

- The default split between a sidebar or panel and the main content is about 38.2% / 61.8%. The splitter stays draggable.
- Default dialog and main-window shapes may approach φ:1, but a saved window position wins.
- Spacing and type sizes come from an 8px base: `round(8 × φ^n)`, then converted to device pixels for the current DPI. The steps are about 8, 13, 21, and 34.
- Icon and button sizes use the same steps. Do not add a separate set of arbitrary sizes.
- The default split between the control panel and the video area may use φ, but the video picture stays 16:9. Extra window width goes to the panel or to empty space. Do not stretch the picture to another ratio.
- Do not use φ if it would make a hit target too small, clip text, or break 16:9.

The rebuilt UI uses one chrome palette, Segoe UI, φ spacing, rounded hover and checked states, and Lucide-style stroke icons on the side bar. Dark is the default. Light uses the same spacing with a light chrome.

Before, main window:

![Before, main window](images/v15-before-main.png)

Before, settings:

![Before, settings](images/v15-before-settings.png)

After, dark main window:

![After, dark main window](images/v15-after-main-dark.png)

After, light main window:

![After, light main window](images/v15-after-main-light.png)

After, settings:

![After, settings](images/v15-after-settings.png)

</details>
