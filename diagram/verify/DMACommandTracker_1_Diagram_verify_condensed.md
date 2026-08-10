# Kiểm tra sơ đồ (bản rút gọn): DMACommandTracker_1_Diagram.drawio

**Ngày kiểm:** 2026-08-07

**Tiêu chuẩn:** khối = từ khoá cô đọng, chi tiết nằm ở tài liệu văn bản — KHÔNG tính thiếu độ rộng bit / thiếu trích dẫn `sv:LINE` trong khối / thiếu một vế điều kiện AND / thiếu liệt kê đầy đủ thanh ghi là lỗi. Chỉ tính lỗi khi: phát biểu **sai** hoặc **gây hiểu nhầm** về RTL, tên tín hiệu/khối/instance sai hoặc không tồn tại, nhãn mô tả **sai chức năng**, chữ **tràn/cắt** khỏi hộp, hoặc lỗi XML.

**RTL đối chiếu:**

- `document/StoreController/DMACommandTracker_1.sv` — đọc toàn bộ **136/136 dòng**:
  - sv:1-63 — khối macro chuẩn do CIRCT firtool-1.75.0 sinh (STOP_COND, ASSERT_VERBOSE_COND, RANDOMIZE), không mang ngữ nghĩa thiết kế.
  - sv:64-76 — khai báo module và **đúng 10 cổng**: `clock`, `reset`, `io_alloc_valid`, `io_alloc_ready`, `io_alloc_bits_tag_rob_id[5:0]`, `io_alloc_bits_bytes_to_read[13:0]`, `io_request_returned_valid`, `io_cmd_completed_ready`, `io_cmd_completed_valid`, `io_cmd_completed_bits_tag_rob_id[5:0]`, `io_busy`. **Không tồn tại** cổng `bytes_read` dưới bất kỳ dạng nào.
  - sv:78-80 — 3 thanh ghi trạng thái: `cmds_0_valid`, `cmds_0_tag_rob_id[5:0]`, `cmds_0_bytes_left[13:0]` (đúng **một** slot, không có `cmds_1`).
  - sv:81 — `io_cmd_completed_valid_0 = cmds_0_valid & cmds_0_bytes_left == 14'h0`.
  - sv:82 — `_GEN = io_request_returned_valid & ~reset`; sv:99 — `_GEN_0 = io_alloc_valid & ~cmds_0_valid`.
  - sv:83-98 — khối assertion mô phỏng (`ifndef SYNTHESIS`): sv:85-90 kiểm `cmds_0_valid`, sv:91-96 kiểm `bytes_left >= bytes_read`.
  - sv:100-110 — `always @(posedge clock)`: sv:101-102 assert; sv:103 cập nhật `cmds_0_valid`; sv:104-105 ghi `tag_rob_id` khi `_GEN_0`; sv:106-107 **giảm `bytes_left` đi đúng 14'h1** khi `io_request_returned_valid`; sv:108-109 nạp `bytes_left <= io_alloc_bits_bytes_to_read` ở nhánh `else if (_GEN_0)`.
  - sv:111-130 — khởi tạo ngẫu nhiên (mô phỏng), không ánh xạ lên sơ đồ.
  - sv:131-134 — 4 assign đầu ra: `io_alloc_ready = ~cmds_0_valid`, `io_cmd_completed_valid = io_cmd_completed_valid_0`, `io_cmd_completed_bits_tag_rob_id = cmds_0_tag_rob_id`, `io_busy = cmds_0_valid`.
  - **Không có sub-module instance nào** trong module này.
- `document/StoreController/StoreController.sv` sv:500-513 — chỉ dùng để đối chứng ngữ cảnh (không dùng làm căn cứ vẽ): instance `cmd_tracker`, `io_alloc_bits_bytes_to_read` được cấp bằng biểu thức **đếm số hàng/khối DMA** (`pool_porows*pool_pocols*…`, `mvout_1d_rows`, `rs2[53:48]*blocks`) và `io_request_returned_valid` nối tới `io_dma_resp_valid`. Ngữ cảnh này xác nhận ghi chú "đếm phản hồi, không đếm byte" trên sơ đồ là đúng ở cả cấp cha.
- `document/StoreController/diagram/DMACommandTracker_1_Diagram.drawio` — đọc toàn bộ **125 dòng XML** (32 `mxCell`: 2 cell gốc + 18 vertex + 12 edge).

---

## Findings (3)

| # | Mức | Loại | Phần tử | Vấn đề | Cách sửa | Xử lý |
|---|-----|------|---------|--------|----------|-------|
| 1 | Minor | citation | `legend` — chuỗi "allocation sv:99/104-109" | Dải trích dẫn `104-109` **bao trùm cả sv:106-107**, vốn là phép **giảm bộ đếm** theo `io_request_returned_valid` chứ không phải hành vi cấp phát (chính legend đã trích riêng "decrement sv:106-107"). Ngược lại, dải này **bỏ sót sv:103** — chính là dòng `cmds_0_valid <= ~(reset \| …) & (_GEN_0 \| cmds_0_valid)` nơi `_GEN_0` **set** `cmds_0_valid` lên 1, tức là hành vi cấp phát cốt lõi mà hộp `alloc_logic` và nhãn cạnh "set slot" đang mô tả. Kỹ sư lần theo trích dẫn sẽ rơi đúng vào dòng của chức năng khác và không tìm thấy dòng set valid. | Đổi thành `allocation sv:99/103-105/108-109`. (Nếu muốn ngắn hơn: `allocation sv:99/103-105, 108-109`.) | CHƯA SỬA — chờ áp dụng |
| 2 | Minor | rtl-fact | Cạnh `bus_cmds_busy`, nhãn `cmds_0.valid` | Netlist đã phẳng hoá tên bundle: định danh thực trong `.sv` là **`cmds_0_valid`** (sv:78, 103, 134), dạng dấu chấm `cmds_0.valid` **không tồn tại** trong file và không grep được. Các nhãn khác trên trang đều dùng đúng dạng netlist (`io_alloc_*`, `bytes_left`, `tag_rob_id`), riêng nhãn này lệch quy ước. | Đổi nhãn cạnh thành `cmds_0_valid`. | CHƯA SỬA — chờ áp dụng |
| 3 | Minor | readability | Hộp cổng `in_req` (`io_request_returned_valid` / `(pulse only)`), `width=200`, `fontSize=15`, `fontStyle=1` (đậm) | Đo bằng metric Helvetica-Bold thật: chuỗi `io_request_returned_valid` rộng **188 px** trên bề rộng khả dụng **192 px** (200 − 2×4 px padding) → lấp **98 %** hộp, chỉ còn ~2 px lề mỗi bên. Chuỗi là **một token liền không có dấu cách**, nên khi trình kết xuất thay thế font (Helvetica → DejaVu Sans hoặc font hệ thống rộng hơn ~5-8 %) thì **không thể xuống dòng** và chữ sẽ tràn/chạm viền hộp. Đây là hộp chật nhất trang; tất cả hộp còn lại đều ≤ 95 %. | Nới `in_req` lên `width=230` (giữ `x=6`, không đụng `boundary` ở `x=246`), hoặc hạ `fontSize` xuống `14` (khi đó rộng 176/222 px). Ưu tiên nới bề rộng để đồng nhất với `in_alloc` cùng cột. | CHƯA SỬA — chờ áp dụng |

**Không có finding mức Critical hoặc Major.**

---

## Đã kiểm và KHÔNG phát hiện lỗi

### A. Tính đúng của nội dung khối (rtl-fact) — đối chiếu từng chuỗi văn bản còn hiển thị

| Phần tử | Nội dung trên sơ đồ | Đối chứng RTL | Kết luận |
|---|---|---|---|
| `title` | "1-entry in-flight DMA Command Tracker (cmds_0)" | Đúng 3 reg `cmds_0_*` (sv:78-80), không có slot thứ hai | Đúng |
| `boundary` | `DMACommandTracker_1` | sv:64 | Đúng tên module |
| `cmds_rf` | "cmds_0 Register (1 slot)" | sv:78-80 | Đúng |
| `cmds_0` | `valid` / `tag_rob_id[5:0]` / `bytes_left[13:0]` | sv:78, 79 (`[5:0]`), 80 (`[13:0]`) | Đúng cả tên lẫn bề rộng |
| `alloc_logic` | "Capture tag + response count into the free slot / Back-pressure while busy" | Ghi tag sv:104-105, nạp bộ đếm sv:108-109, điều kiện slot rỗng `_GEN_0` sv:99, `io_alloc_ready = ~cmds_0_valid` sv:131 | Đúng; "response count" nhất quán với ghi chú legend và với cấp cha (StoreController.sv sv:506 cấp số hàng/khối) |
| `update_logic` | "One response pulse decrements bytes_left by 1 (counts responses, not bytes)" | sv:106-107 trừ đúng hằng `14'h1` theo `io_request_returned_valid` | Đúng chính xác |
| `completion_logic` | "Slot valid and bytes_left = 0 → report done with its tag / Free the slot on handshake" | sv:81 là phép AND hai vế `cmds_0_valid & bytes_left==0`; sv:132-133 phát valid + tag; sv:103 xoá valid khi `io_cmd_completed_ready & io_cmd_completed_valid_0` | Đúng — đã nêu **cả hai vế** của điều kiện AND (finding #1 của lượt relan2 đã được khắc phục) |
| `busy_logic` | "asserted while the slot holds an in-flight command" | `io_busy = cmds_0_valid` (sv:134) | Đúng. Đọc cùng hộp `completion_logic` ("Free the slot on handshake") thì suy ra chính xác rằng busy chỉ hạ khi bắt tay hoàn tất/reset — không gây hiểu nhầm |
| `in_alloc` | `io_alloc_*` (`*valid`, `*bits_tag_rob_id`, `*bits_bytes_to_read`) | sv:67, 69, 70 | Đúng 3/3 tên |
| `in_req` | `io_request_returned_valid` (pulse only) | sv:71; toàn bộ 10 cổng sv:65-75 xác nhận không có trường `bits_*` nào của `request_returned` | Đúng; "pulse only" phản ánh đúng việc chỉ tồn tại bit valid |
| `in_comp` | `io_cmd_completed_*` (`*ready`) | sv:72 (input) | Đúng chiều |
| `out_alloc` | `io_alloc_*` (`*ready`) | sv:68 (output), sv:131 | Đúng chiều |
| `out_comp` | `io_cmd_completed_*` (`*valid`, `*bits_tag_rob_id`) | sv:73-74, sv:132-133 | Đúng |
| `out_busy` | `io_busy` | sv:75, sv:134 | Đúng |
| `in_clk` / `in_rst` | `clock` / `reset` | sv:65-66 | Đúng |

Nhãn cạnh: "alloc payload" (in_alloc→alloc_logic), "set slot" (alloc↔cmds_rf, khớp sv:103-105/108-109), "decrement" (update↔cmds_rf, khớp sv:106-107), "read tag, clear slot" (completion↔cmds_rf, khớp sv:81/103/133), "done + tag" (completion→out_comp, khớp sv:132-133) — **tất cả đều mô tả đúng chức năng**, không có nhãn nào mô tả sai chiều hay sai hành vi. Sơ đồ **không vẽ instance con nào** — đúng với RTL (module không có sub-module).

### B. Nội dung hộp Legend/RTL-note

- Bảng màu: 6 vai trò liệt kê trong legend khớp đúng 6 mã `fillColor` thực dùng trên trang (`#f8cecc` clk/rst, `#ffe6cc` allocation, `#e1d5e7` DMA response, `#d4edda` completion, `#fff2cc` busy, `#e1bee7` slot register). Không thừa, không thiếu, không sai mã hex.
- Quy ước mũi tên "Solid wide arrow = multi-bit bus, thin line = 1-bit signal" **đúng 12/12 cạnh**: 5 `flexArrow` đều mang dữ liệu nhiều bit (`alloc payload`, `set slot`, `decrement`, `read tag, clear slot`, `done + tag`); 7 đường mảnh đều là 1 bit (`clock`, `reset`, `io_request_returned_valid`, `io_cmd_completed_ready`, `cmds_0_valid`, `io_alloc_ready`, `io_busy`).
- Trích dẫn `sv:NN` — kiểm từng số dòng:
  - `slot registers sv:78-80` → đúng 3 dòng khai báo reg.
  - `decrement sv:106-107` → đúng dòng `if (io_request_returned_valid) cmds_0_bytes_left <= cmds_0_bytes_left - 14'h1;`.
  - `completion sv:81/103` → sv:81 đúng là `io_cmd_completed_valid_0`; sv:103 đúng là dòng xoá `cmds_0_valid` khi bắt tay.
  - `outputs sv:131-134` → đúng trọn 4 assign đầu ra (sv:135 là `endmodule`).
  - `assertions sv:85-98` → sv:85-90 và sv:91-96 đúng là 2 assertion mô phỏng, sv:97-98 là `end`/`endif` bao khối; phạm vi trỏ đúng vùng cần dẫn.
  - Chỉ dải `allocation sv:99/104-109` là chưa chuẩn → **finding #1**.
- Ghi chú kỹ thuật: "the module has no bytes_read port, so bytes_left counts response pulses rather than bytes" — **đúng tuyệt đối** (danh sách cổng sv:65-75 không có `bytes_read`; phép trừ sv:107 là hằng `14'h1`). "The decrement is unguarded and wraps if a response arrives at zero; only simulation assertions catch this" — **đúng**: sv:106 chỉ gate bằng `io_request_returned_valid`, không gate theo `cmds_0_valid` hay `bytes_left > 0`, nên xung lạc khi `bytes_left == 0` sẽ cuộn về `14'h3FFF`; 2 assertion nằm trong `` `ifndef SYNTHESIS `` (sv:83-98) nên bị loại khỏi tổng hợp. Đây là 2 quirk quan trọng nhất của module và đã được đặt đúng chỗ (hộp ghi chú, không nhồi vào khối).
- Chuỗi "build 3C8G" đồng nhất với 3 sơ đồ còn lại trong cùng thư mục (`ram_2x274`, `Queue2_GemminiCmd`, `StoreController`); không đối chứng được từ header `.sv` (header chỉ ghi "Generated by CIRCT firtool-1.75.0") nhưng cũng không mâu thuẫn — không lập finding.

### C. XML / render health

- **32 `mxCell`**, toàn bộ `id` **duy nhất** (đã `sort | uniq -c`, không có id trùng).
- **12/12 cạnh** có đủ `source=` và `target=`, và cả 24 tham chiếu đều trỏ tới id vertex **có thật** (`in_clk`, `in_rst`, `in_alloc`, `in_req`, `in_comp`, `alloc_logic`, `update_logic`, `completion_logic`, `cmds_rf`, `busy_logic`, `boundary`, `out_alloc`, `out_comp`, `out_busy`). Không có cạnh treo, không có cạnh chỉ dùng `sourcePoint`/`targetPoint`.
- **0 lần xuất hiện chuỗi `.scala`** trong toàn file — tuân thủ quy ước dự án (chỉ trích `.sv:LINE`).
- Có **hộp Legend** (`legend_title` + `legend`) đầy đủ bảng màu, quy ước mũi tên, nguồn RTL và ghi chú quirk.
- **`fontFamily=Helvetica` có mặt ở 30/30 cell có thuộc tính `style`** (2 cell còn lại là `id="0"`/`id="1"` gốc, không có style).
- Trang `pageWidth=1700` `pageHeight=1200` `background=#FFFFFF` `grid=1`; toàn bộ hình nằm trong khung trang (biên phải xa nhất `x=1666 < 1700`, biên dưới xa nhất `y=999 < 1200`).

### D. Text fit / bố cục (đo bằng metric Helvetica & Helvetica-Bold thật, line-height 1.2 và 1.35)

Kết quả đo 18 hộp — **không hộp nào tràn theo chiều dọc**, và trừ `in_req` (finding #3) không hộp nào chạm ngưỡng bề rộng:

| Hộp | fs | Rộng chữ / khả dụng | Số dòng sau wrap | Cao chữ / hộp |
|---|---|---|---|---|
| `title` | 26B | 962 / 1172 | 1 | 31 / 40 |
| `cmds_0` | 17B | 125 / 552 | 4 | 82 / 145 |
| `alloc_logic` | 16B | 226 / 282 (80 %) | 5 | 96 / 180 |
| `update_logic` | 16B | 228 / 282 (81 %) | 5 | 96 / 180 |
| `completion_logic` | 16B | 210 / 342 (61 %) | 5 | 96 / 180 |
| `busy_logic` | 17B | 527 / 1022 | 1 | 20 / 90 |
| `in_alloc` | 15B | 175 / 192 (91 %) | 3 | 54 / 110 |
| **`in_req`** | 15B | **188 / 192 (98 %)** | 2 | 36 / 110 |
| `in_comp` | 17B | 170 / 192 (89 %) | 2 | 41 / 70 |
| `out_comp` | 14B | 164 / 172 (95 %, **có dấu cách nên xuống dòng được**) | 2 | 34 / 80 |
| `out_alloc` / `out_busy` | 17B | 79 / 172; 64 / 172 | 2; 1 | 41 / 80; 20 / 40 |
| `legend` | 12 | dòng dài nhất 976 / 1012 | 6 (dòng "Notes:" tự xuống 2 dòng) | 110 / 130 (ở lh=1.35 là 121 / 130) |

- Hộp `legend` là hộp dày chữ nhất nhưng vẫn còn dư ≥ 9 px chiều cao kể cả ở giả định line-height 1.35 — chấp nhận được, và đây đúng là nơi tài liệu chủ trương dồn chi tiết.
- **Mức cô đọng của khối đạt yêu cầu**: 4 khối chức năng đều ≤ 5 dòng, dòng dài nhất 29 ký tự, không khối nào còn chứa phương trình Verilog hay số dòng `sv:NN` — đúng chủ trương "khối = từ khoá".
- **Chồng lấn hộp**: quét AABB toàn bộ 18 vertex → chỉ có 3 quan hệ **lồng nhau chủ đích** (`boundary` chứa 6 khối con + legend; `cmds_rf` chứa `cmds_0`; `legend_title` đặt chồng lên góc trên-trái `legend`, đã được bù bằng `spacingTop=24` nên không đè chữ). Mẫu `legend_title` chồng `legend` là tiền lệ dùng thống nhất ở cả 4 sơ đồ trong thư mục. **Không có chồng lấn ngoài ý muốn.**
- **Định tuyến cạnh**: các đoạn dọc đều đi đúng khe hở giữa các khối — `bus_cmds_busy` tại `x≈941` lọt đúng khe giữa `update_logic` (kết thúc `x=916`) và `completion_logic` (bắt đầu `x=966`); `bus_alloc_out` tại `x=601` lọt đúng khe giữa `alloc_logic` (kết thúc `x=576`) và `update_logic` (bắt đầu `x=626`); 2 đoạn ngang `y=679` và `y=699` nằm gọn trong dải trống giữa hàng khối logic (kết thúc `y=659`) và `busy_logic` (bắt đầu `y=739`). Không có đường nào cắt xuyên qua hộp; chỉ có các giao cắt đường-với-đường thông thường của sơ đồ khối.

### E. Xác nhận các finding của lượt kiểm trước đã được xử lý

3 finding Minor của `DMACommandTracker_1_Diagram_verify_relan2.md` đều đã khép trong bản rút gọn này: (1) `completion_logic` nay nêu đủ hai vế `Slot valid and bytes_left = 0`; (2) tính chất "trừ không được bảo vệ, cuộn về 14'h3FFF" đã được đưa vào hộp ghi chú RTL; (3) hành vi set valid khi cấp phát đã được biểu đạt bằng nhãn cạnh "set slot".

---

## Kết luận

**(a) Về tính đúng đắn:** Sơ đồ **đúng về mặt RTL**. Không phát hiện bất kỳ phát biểu nào sai hoặc gây hiểu nhầm về hành vi phần cứng, không có tín hiệu/khối/instance bịa đặt, không có nhãn nào mô tả sai chức năng, không có sai lệch tên cổng hay bề rộng bit. Hai quirk quan trọng nhất của module (không có cổng `bytes_read` nên bộ đếm đếm phản hồi; phép trừ không được bảo vệ, có thể cuộn vòng) đều đã được ghi đúng và đặt đúng chỗ trong hộp ghi chú. Hai vấn đề còn lại thuộc mức Minor và **thuần hình thức**: một dải trích dẫn dòng chưa chuẩn (finding #1) và một nhãn cạnh viết dạng dấu chấm thay vì dạng netlist gạch dưới (finding #2) — cả hai không làm sai lệch cách hiểu chức năng.

**(b) Về độ đọc được / độ gọn:** **Đạt yêu cầu** cho bộ tài liệu chính thức. Chủ trương rút gọn đã được thực thi nhất quán: 4 khối chức năng đều ≤ 5 dòng và ≤ 29 ký tự/dòng, không khối nào còn chứa biểu thức Verilog hay trích dẫn dòng; toàn bộ chi tiết đã được dồn về hộp Legend/RTL-note ở đáy trang. Đo bằng metric Helvetica thật cho thấy **không hộp nào bị tràn hoặc cắt chữ**; chỉ duy nhất hộp cổng `in_req` lấp 98 % bề rộng với một token không thể xuống dòng (finding #3) — rủi ro tràn khi thay thế font, nên nới bề rộng cho an toàn.

**Khuyến nghị phát hành:** sơ đồ **đủ điều kiện đưa vào bộ tài liệu chính thức ở trạng thái hiện tại**; 3 finding Minor nên gộp vào đợt chỉnh sửa kế tiếp (ưu tiên #3 vì ảnh hưởng trực tiếp tới bản in/xuất PDF), không cần chặn phát hành. **Người kiểm không chỉnh sửa file `.drawio`** — đúng vai trò read-only của thư mục `diagram/verify/`.
