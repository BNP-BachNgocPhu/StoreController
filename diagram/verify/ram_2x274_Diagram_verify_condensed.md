# Kiểm tra sơ đồ (bản rút gọn): ram_2x274_Diagram.drawio

**Ngày kiểm:** 2026-08-07

**Tiêu chuẩn:** khối = từ khoá cô đọng, chi tiết nằm ở tài liệu văn bản — KHÔNG tính thiếu độ rộng bit / thiếu trích dẫn `sv:NN` trong khối / thiếu vế AND phụ / không liệt kê hết thanh ghi là lỗi. Chỉ báo lỗi khi: phát biểu SAI hoặc GÂY HIỂU NHẦM về RTL; tín hiệu–khối–instance không tồn tại; sai tên; nhãn tóm tắt mô tả sai chức năng; và các vấn đề tràn chữ / bố cục / XML.

**RTL đối chiếu:**

- `document/StoreController/ram_2x274.sv` — đọc toàn bộ **sv:1-35** (file 36 dòng, dòng 35 trống):
  - `module ram_2x274(...)` sv:3, danh sách cổng sv:4-11: `R0_addr` (input, 1-bit) sv:4, `R0_en` (input, 1-bit) sv:5, `R0_clk` (input, 1-bit) sv:6, `R0_data` (output `[273:0]`) sv:7, `W0_addr` (input, 1-bit) sv:8, `W0_en` (input, 1-bit) sv:9, `W0_clk` (input, 1-bit) sv:10, `W0_data` (input `[273:0]`) sv:11 — tổng cộng **đúng 8 cổng**, không có `reset`.
  - `reg [273:0] Memory[0:1];` sv:14 — mảng 2 phần tử × 274-bit.
  - Ghi đồng bộ sv:15-18: `always @(posedge W0_clk) if (W0_en & 1'h1) Memory[W0_addr] <= W0_data;`
  - Khối khởi tạo ngẫu nhiên chỉ dùng cho mô phỏng sv:19-32 (`ENABLE_INITIAL_MEM_` / `RANDOMIZE_MEM_INIT`), không tổng hợp.
  - Đọc tổ hợp sv:33: `assign R0_data = R0_en ? Memory[R0_addr] : 274'bx;`
  - `endmodule` sv:34. Không có sub-module instance nào (leaf module).
  - Xác nhận `R0_clk` chỉ xuất hiện đúng 1 lần trong toàn file (dòng khai báo cổng sv:6), không được tham chiếu ở bất kỳ `always`/`assign` nào.
- `document/StoreController/Queue2_GemminiCmd.sv` sv:214-223 — ngữ cảnh instance `ram_2x274 ram_ext` (`R0_en` bị buộc `1'h1`, `R0_clk`/`W0_clk` cùng nối `clock`), dùng để đối chiếu ý nghĩa cổng, không dùng làm căn cứ vẽ.
- `document/3C8G_32x32_fixedpoint_ndyn_062826/ram_2x274.sv` — `diff` với file đang kiểm: **IDENTICAL**, xác nhận tuyên bố `build 3C8G` trong Legend là đúng.
- Đối chiếu quy ước nội bộ (không phải căn cứ RTL): `diagram/DMACommandTracker_1_Diagram.drawio`, `diagram/Queue2_GemminiCmd_Diagram.drawio`, `diagram/StoreController_Diagram.drawio`.

**Sơ đồ đã đọc toàn bộ:** `diagram/ram_2x274_Diagram.drawio`, 121 dòng XML thuần, 29 `mxCell` (17 vertex + 10 edge + 2 cell gốc), 23 nhãn `value=` có nội dung.

---

## Findings (4)

| # | Mức | Loại | Phần tử | Vấn đề | Cách sửa | Xử lý |
|---|-----|------|---------|--------|----------|-------|
| 1 | Minor | xml | `legend_title` (dòng 112) và `legend` (dòng 115) | Sai thứ tự z-order. Trong draw.io, cell xuất hiện **sau** trong `<root>` được vẽ **đè lên** cell trước. `legend_title` (chữ "Legend", `fillColor=none`, hình học `x=320 y=800 w=200 h=20`) nằm TRƯỚC `legend` (hộp `fillColor=#fafafa` đục, `x=320 y=800 w=1060 h=115`) và bị hộp này bao trọn (kiểm bằng script: cặp `legend_title × legend` giao nhau 200×20, dạng containment). Hệ quả: khi render, chữ tiêu đề **"Legend" bị nền `#fafafa` phủ kín và biến mất**; hộp chú giải trên trang sẽ không có tiêu đề. Đây là lỗi hiển thị thực, không phải nhận xét thẩm mỹ — và không nhất quán với `Queue2_GemminiCmd_Diagram.drawio` trong cùng bộ, nơi thứ tự đã đúng (`q_legend` dòng 147 trước, `q_legend_title` dòng 150 sau). | Di chuyển toàn bộ `<mxCell id="legend_title" .../>` xuống **sau** `<mxCell id="legend" .../>` trong `<root>`, đúng như mẫu `q_legend` / `q_legend_title` của `Queue2_GemminiCmd_Diagram.drawio`. Không cần đổi toạ độ hay style. | CHƯA SỬA — chờ áp dụng |
| 2 | Minor | readability | `e_w0clk` (dòng 52) và `e_r0clk` (dòng 55) | Cả hai mũi tên clock đều kết thúc tại **cạnh trái hộp `boundary`** (`target="boundary"`, `entryY=0.027` → y≈113 cho `W0_clk`; `entryY=0.099` → y≈174 cho `R0_clk`), cùng màu `#b85450`, cùng `strokeWidth=2`, cùng kiểu đầu mũi tên. Trên trang in, `W0_clk` — clock **duy nhất** tạo ra hành vi ghi đồng bộ (sv:15, `always @(posedge W0_clk)`) — trông **giống hệt** `R0_clk` là cổng chết. Đồng thời khối `wr_ctrl` phát biểu "on the clock edge" nhưng không có tín hiệu clock nào chạy tới nó trên hình; kỹ sư chỉ đọc sơ đồ không xác định được clock nào điều khiển đường ghi. (Nhãn `(declared, unused)` ở hộp `in_r0_clk` và câu ghi chú trong Legend có giải toả phần nào, nên xếp mức Minor chứ không phải Major.) | Đổi `target` của `e_w0clk` từ `boundary` sang `wr_ctrl` (vào cạnh trái, ví dụ `entryX=0;entryY=0.7`) để clock ghi nối đúng khối tiêu thụ; giữ `e_r0clk` dừng ở `boundary` nhưng đổi sang nét đứt xám (`dashed=1;strokeColor=#999999`) để phân biệt cổng chết. | CHƯA SỬA — chờ áp dụng |
| 3 | Minor | readability | `wr_ctrl` (dòng 13) và `rd_mux` (dòng 25) | Hai khối này vẫn giữ **câu văn xuôi tiếng Anh đủ chủ–vị dài 2 dòng**, là nội dung văn xuôi duy nhất còn lại trên trang (mọi hộp khác đã ở dạng từ khoá): "Enabled write stores the input word / into the addressed entry on the clock edge" (77 ký tự) và "Addressed entry is driven to the output / with no clock edge, undefined when disabled" (82 ký tự). Nội dung **không sai** so với RTL, và **không tràn hộp** (đo bằng metric Helvetica-Bold: dòng dài nhất của `wr_ctrl` = 325.4px / 376px khả dụng = 86.5%; của `rd_mux` = 343.2px / 376px = 91.3%; chiều cao chữ 86px < 140px). Nhưng theo tiêu chuẩn rút gọn mới, đây là hai khối duy nhất chưa đạt dạng từ khoá, và nghịch lý là bản từ khoá lại **ngắn hơn mà chính xác hơn**. | Thay bằng biểu thức RTL cô đọng, ví dụ `wr_ctrl` → "Write Port — sync\nW0_en → Memory[W0_addr] ← W0_data\n@ posedge W0_clk"; `rd_mux` → "Read Port — comb\nR0_en ? Memory[R0_addr] : 274'bx". Cả hai đều ngắn hơn hiện tại, vừa hộp 380×140 thoải mái ở fontSize 16. | CHƯA SỬA — chờ áp dụng |
| 4 | Minor | rtl-fact | `bus_mem_rd` (dòng 102), nhãn "read selected entry" | Nhãn đặt trên cạnh `mem_array` → `rd_mux`, tức **trước** khối thực hiện việc chọn. Trên chính sơ đồ này, `R0_addr` được nối vào `rd_mux` (cạnh `bus_r0addr`, dòng 97) chứ không nối vào `mem_array`, nghĩa là mux chọn nằm trong `rd_mux` — phù hợp RTL sv:33, nơi `Memory[R0_addr]` được đánh giá ngay trong biểu thức assign đọc. Vì vậy cạnh này thực chất mang **cả 2 phần tử ứng viên**, việc chọn xảy ra ở đích chứ chưa xảy ra ở nguồn; nhãn "read selected entry" tự mâu thuẫn nhẹ với chính topology của hình. (Nhãn đối xứng phía ghi "write selected entry" trên `bus_wrctrl_mem` thì ĐÚNG, vì `W0_addr` đi vào `wr_ctrl` và việc chọn entry được áp tại mảng theo sv:17.) Mức độ gây hiểu nhầm thấp — đây là cách nói tắt thông dụng ở mức sơ đồ khối — nên xếp Minor. | Đổi nhãn `bus_mem_rd` thành "2 entries → mux" hoặc "Memory[0] / Memory[1]" để phản ánh đúng rằng mux chọn nằm ở `rd_mux`. Giữ nguyên "write selected entry" ở phía ghi. | CHƯA SỬA — chờ áp dụng |

**Thống kê:** 0 Critical, 0 Major, 4 Minor — trong đó 1 `rtl-fact`, 2 `readability`, 1 `xml`, 0 `citation`.

---

## Đã kiểm và KHÔNG phát hiện lỗi

### A. Tính đúng đắn RTL của mọi chữ còn lại trên hình (23/23 nhãn)

- **Tiêu đề** "ram_2x274 — 2-entry × 274-bit Memory (1R / 1W, async read, sync write)": đúng toàn bộ 5 mệnh đề. `Memory[0:1]` = 2 phần tử (sv:14); `[273:0]` = 274-bit (sv:7, sv:11, sv:14); đúng 1 cổng đọc `R0_*` và 1 cổng ghi `W0_*`, không có cổng thứ ba; ghi theo `posedge W0_clk` = sync (sv:15); đọc là `assign` tổ hợp không qua thanh ghi = async (sv:33).
- **`boundary`** = "ram_2x274" — khớp tên module sv:3.
- **8/8 hộp cổng** đúng tên, đúng chiều, đúng số lượng (7 input bên trái, 1 output bên phải), không bịa thêm và không thiếu cổng nào: `W0_clk`, `R0_clk`, `W0_en`, `W0_addr`, `W0_data[273:0]`, `R0_en`, `R0_addr`, `R0_data[273:0]`. Chú thích "(1-bit)" ở `W0_addr`/`R0_addr` đúng vì sv:4 và sv:8 khai báo `input` không có dải bit. Chú thích "(274-bit payload)" ở `W0_data`/`R0_data` đúng với `[273:0]`.
- **`in_r0_clk` = "R0_clk (declared, unused)"** — xác minh bằng grep: `R0_clk` chỉ xuất hiện tại sv:6, không có trong khối `always` (sv:15 dùng `W0_clk`) và không có trong `assign` đọc (sv:33). Phát biểu này ĐÚNG và là thông tin có giá trị cao. (Đây chính là finding Minor #2 của lượt kiểm trước, nay đã được khắc phục.)
- **`mem_array`** = "Memory[0:1]  (2 entries × 274-bit)" — khớp chính xác sv:14, cả tên mảng, dải chỉ số lẫn độ rộng.
- **`mem_0` / `mem_1`** = "Memory[0] [273:0]" / "Memory[1] [273:0]" — đúng 2 phần tử của mảng, đúng độ rộng, không vẽ thừa phần tử thứ ba.
- **`wr_ctrl`** = "Write Port — synchronous / Enabled write stores the input word into the addressed entry on the clock edge" — mô tả đúng chức năng sv:15-18. Việc lược bỏ vế `& 1'h1` là hợp lệ (`W0_en & 1 ≡ W0_en`, không đổi hành vi) và theo tiêu chuẩn mới không tính là lỗi.
- **`rd_mux`** = "Read Port — combinational / Addressed entry is driven to the output with no clock edge, undefined when disabled" — mô tả đúng sv:33, kể cả nhánh `274'bx` khi `R0_en=0` được diễn đạt chính xác là "undefined". "with no clock edge" đúng vì assign tổ hợp không phụ thuộc clock nào.
- **`bus_wrctrl_mem`** = "write selected entry" — đúng sv:17 `Memory[W0_addr] <= W0_data` (chỉ 1 entry được ghi, không phải cả mảng). Đây là finding Minor #1 của lượt kiểm trước, nay đã được khắc phục.
- **Nhãn cạnh** `W0_addr`, `W0_data[273:0]`, `R0_addr`, `R0_data[273:0]` — trùng khớp tuyệt đối tên cổng và dải bit trong RTL, không có tên tín hiệu bịa.
- **Không có khối / instance / thanh ghi bịa**: `ram_2x274.sv` là leaf module, không chứa instance con nào; sơ đồ chỉ vẽ 3 khối chức năng tự đặt tên (`wr_ctrl`, `mem_array`, `rd_mux`) đúng thông lệ nhóm logic, không dựng hộp giả danh instance. Module không có cổng `reset` và sơ đồ cũng không vẽ hộp reset — đúng.
- **Lược bỏ có chủ đích hợp lệ**: khối `ENABLE_INITIAL_MEM_` / `RANDOMIZE_MEM_INIT` (sv:19-32) là logic chỉ tồn tại khi mô phỏng, không tổng hợp, việc không vẽ là đúng thông lệ đã áp dụng cho các sơ đồ khác cùng bộ.

### B. Trích dẫn (citation)

- `sv:14` → `reg [273:0] Memory[0:1];` = "memory array" — **ĐÚNG**.
- `sv:15-18` → khối `always @(posedge W0_clk) ... end` = "synchronous write" — **ĐÚNG**, bao trọn đúng phạm vi khối (sv:15 mở, sv:18 đóng).
- `sv:33` → `assign R0_data = R0_en ? Memory[R0_addr] : 274'bx;` = "combinational read" — **ĐÚNG**.
- `build 3C8G` — xác minh bằng `diff` với `document/3C8G_32x32_fixedpoint_ndyn_062826/ram_2x274.sv`: hai file **giống hệt nhau**, tuyên bố nguồn build là đúng.
- **0 lần xuất hiện chuỗi `.scala`** trong toàn file `.drawio` (đếm bằng script), tuân thủ quy tắc dự án — dù RTL gốc có chú thích `@[src/main/scala/chisel3/util/Decoupled.scala:256:91]` ở mọi dòng, không có chú thích nào bị chép sang sơ đồ.

### C. Ghi chú Legend

- "depth 2 makes both address ports a single bit" — **ĐÚNG**, `R0_addr` (sv:4) và `W0_addr` (sv:8) đều khai báo không dải bit.
- "R0_clk is declared but never referenced, because the read path has no clock edge" — **ĐÚNG**, khớp kết quả grep và sv:33.
- Quy ước mũi tên khai báo trong Legend ("Solid wide arrow = multi-bit bus, thin line = 1-bit signal") **nhất quán 10/10 cạnh**: 6 cạnh 1-bit (`e_w0clk`, `e_r0clk`, `e_w0en`, `e_r0en`, `bus_w0addr`, `bus_r0addr`) đều dùng đường mảnh `strokeWidth=2`; 4 cạnh bus 274-bit (`bus_w0data`, `bus_wrctrl_mem`, `bus_mem_rd`, `bus_r0data_out`) đều dùng `shape=flexArrow` `width=18-20`.
- Bảng màu khai báo trong Legend khớp 100% màu thực dùng: `#f8cecc` cho 2 hộp clock; `#dae8fc` cho `in_w0_en`/`in_w0_addr`/`in_w0_data`/`wr_ctrl`; `#d4edda` cho `in_r0_en`/`in_r0_addr`/`out_r0_data`/`rd_mux`; `#e1bee7` cho `mem_array`. Không có màu lạ nằm ngoài chú giải (`mem_0`/`mem_1` nền trắng viền tím `#6a1b9a` hiển nhiên thuộc mảng lưu trữ).

### D. Sức khoẻ XML / render

- **29 `mxCell`, 0 id trùng** (đối chiếu tập id bằng script, không bị false-positive từ chuỗi con `grid="1"` / `page="1"`).
- **10/10 cạnh có đủ `source=` và `target=`, mọi id đều trỏ tới vertex có thật** — không cạnh nào treo lơ lửng bằng `sourcePoint`/`targetPoint` rời rạc.
- **29/29 cell có `style=` đều chứa `fontFamily=Helvetica`** — 0 cell thiếu.
- **Legend tồn tại** (hộp `id="legend"`, đầy đủ 4 mục: bảng màu, quy ước mũi tên, trích dẫn RTL, ghi chú kỹ thuật).
- **Chồng lấn hình học**: quét toàn bộ 136 cặp trong 17 vertex — chỉ có 10 cặp giao nhau và **cả 10 đều là bao chứa có chủ đích**: `boundary` bao các khối bên trong, `mem_array` bao `mem_0`/`mem_1`, `legend` bao `legend_title`. **Không có cặp khối ngang hàng nào chồng lấn ngoài ý muốn** (`wr_ctrl` 170-310, `mem_array` 380-570, `rd_mux` 630-770, `legend` 800-915 — tách rời hoàn toàn theo trục dọc; `mem_0` kết thúc x=830, `mem_1` bắt đầu x=870 — cách nhau 40px). Riêng cặp `legend × legend_title` tuy là bao chứa nhưng gây lỗi z-order, đã ghi ở Finding #1.
- **Legend nằm trong `boundary`** (`boundary` y=90-940, `legend` y=800-915): đối chiếu 3 sơ đồ cùng bộ cho thấy đây là **quy ước nhà** thống nhất (`DMACommandTracker_1`: boundary y=119-999 / legend y=859-989; `Queue2_GemminiCmd`: boundary y=70-990 / legend y=800-950) — **không tính là lỗi**.
- **Mọi hộp nằm trong biên trang** `pageWidth=1700` × `pageHeight=1200` (hộp xa nhất `out_r0_data` kết thúc x=1670; thấp nhất `boundary` kết thúc y=940).

### E. Vừa chữ / dễ đọc (đo định lượng)

Đo bằng bảng độ rộng ký tự Helvetica / Helvetica-Bold thực (AFM, đơn vị/1000 em), chiều cao dòng 1.35×fontSize, trừ `spacingLeft`/`spacingTop` và padding 4px:

| Hộp | Kích thước | fontSize | Dòng dài nhất | Khả dụng | % lấp | Cao chữ / cao hộp | Kết luận |
|-----|-----------|----------|---------------|----------|-------|-------------------|----------|
| `title` | 1140×40 | 26 bold | 1002 px | 1136 px | 88% | 35 / 40 | vừa |
| `wr_ctrl` | 380×140 | 16 bold | 325 px | 376 px | 87% | 86 / 140 | vừa |
| `rd_mux` | 380×140 | 16 bold | 343 px | 376 px | 91% | 86 / 140 | vừa (chật nhất) |
| `mem_array` | 1060×190 | 16 bold | 287 px | 1056 px | 27% | 32 / 190 | vừa |
| `mem_0`/`mem_1` | 200×100 | 18 bold | 92 px | 196 px | 47% | 49 / 100 | vừa |
| `in_w0_data` | 160×80 | 16 bold | 127 px | 156 px | 81% | 43 / 80 | vừa |
| `out_r0_data` | 180×80 | 16 bold | 127 px | 176 px | 72% | 43 / 80 | vừa |
| `in_r0_clk` | 160×46 | 12 bold | 108 px | 156 px | 69% | 32 / 46 | vừa |
| `in_w0_addr`/`in_r0_addr` | 160×50 | 14 bold | 66 px | 156 px | 42% | 38 / 50 | vừa |
| `in_w0_clk`/`in_w0_en`/`in_r0_en` | 160×40 | 16 bold | ≤63 px | 156 px | ≤40% | 22 / 40 | vừa |
| `legend` | 1060×115 | 12 | 902 px | 1050 px | 86% | 105 / 115 | vừa (chật theo chiều cao) |

**Kết quả: 0/17 hộp bị tràn chữ, 0/17 hộp bị xuống dòng ngoài ý muốn, 0/17 hộp bị cắt chữ.** Không có nhãn nào phải wrap thêm dòng so với số dòng tác giả chủ định. Hộp `legend` là chật nhất theo chiều cao (105/115 px, dư 10 px) — vẫn an toàn nhưng khuyến cáo **không thêm chữ vào Legend** nếu chưa nới `height`. Nhãn cạnh (`W0_addr`, `W0_data[273:0]`, `write selected entry`, `R0_addr`, `read selected entry`, `R0_data[273:0]`) đều ngắn (≤179 px) và rơi vào vùng trống giữa các khối, không đè lên hộp nào.

---

## Kết luận

**(a) Về tính chính xác so với RTL:** Sơ đồ **ĐẠT**. Toàn bộ 23 nhãn còn lại trên hình được đối chiếu từng chữ với `ram_2x274.sv`: 8/8 cổng đúng tên và đúng chiều, mảng `Memory[0:1]` đúng độ sâu và độ rộng, ngữ nghĩa ghi đồng bộ (sv:15-18) và đọc tổ hợp kèm nhánh `274'bx` (sv:33) đều được mô tả chính xác. **Không có tín hiệu, khối hay instance nào bịa ra; không có tên module/instance sai; không có khối nào tóm tắt sai chức năng; cả 3 trích dẫn `sv:NN` trong Legend đều trỏ đúng chỗ; tuyên bố `build 3C8G` được xác minh bằng `diff` là chính xác; 0 trích dẫn `.scala`.** Hai finding Minor của lượt kiểm trước (nhãn cạnh ghi thiếu thông tin chọn entry; `R0_clk` không được phân biệt là cổng chết) đều **đã được khắc phục** ở bản rút gọn này. Finding rtl-fact duy nhất còn lại (#4, nhãn `bus_mem_rd`) là sự thiếu chính xác về **vị trí đặt nhãn** so với topology của chính hình vẽ, không phải phát biểu sai về RTL, và ở mức sơ đồ khối sẽ không dẫn kỹ sư đến kết luận sai.

**(b) Về độ dễ đọc / độ gọn:** Sơ đồ **ĐẠT**. Đo định lượng cho thấy **không có hộp nào tràn hoặc cắt chữ** (hộp chật nhất `rd_mux` mới dùng 91% bề ngang, `legend` dùng 91% chiều cao), **không có chồng lấn ngoài ý muốn** (10/10 cặp giao nhau đều là bao chứa có chủ đích), bố cục 3 tầng ghi → mảng → đọc rõ ràng, cổng vào gom trái, cổng ra bên phải. Việc rút gọn đã thành công: 15/17 hộp nay ở dạng từ khoá thuần. Chỉ còn 2 hộp (`wr_ctrl`, `rd_mux`) giữ văn xuôi 2 dòng — chưa đạt trọn tinh thần "từ khoá" nhưng vẫn ngắn, vừa hộp và không rối.

**Đánh giá tổng thể: Sơ đồ ĐỦ ĐIỀU KIỆN đưa vào bộ tài liệu chính thức.** Không có lỗi Critical/Major. Khuyến nghị xử lý trước khi xuất bản **finding #1** (lỗi z-order làm mất hẳn chữ "Legend" khi render — chi phí sửa gần bằng 0, chỉ di chuyển 3 dòng XML) và **finding #2** (nối `W0_clk` vào `wr_ctrl` để phân biệt clock sống với clock chết). Finding #3 và #4 là chỉnh trau, có thể gộp vào lượt sửa sau, không chặn xuất bản.
