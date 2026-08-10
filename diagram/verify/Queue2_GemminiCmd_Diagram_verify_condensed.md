# Kiểm tra sơ đồ (bản rút gọn): Queue2_GemminiCmd_Diagram.drawio

**Ngày kiểm:** 2026-08-07

**Tiêu chuẩn:** khối = từ khoá cô đọng, chi tiết nằm ở tài liệu văn bản — KHÔNG tính thiếu độ rộng bit / thiếu trích dẫn trong khối là lỗi. Chỉ ghi nhận: phát biểu SAI hoặc GÂY HIỂU NHẦM về RTL, tên tín hiệu/khối/instance không tồn tại, khối mô tả sai chức năng, lỗi XML/kết nối, và lỗi tràn chữ / khó đọc.

**Tệp kiểm tra:** `/data/phubn/chipyard/document/StoreController/diagram/Queue2_GemminiCmd_Diagram.drawio` (156 dòng XML, 17 vertex, 18 edge)

**RTL đối chiếu:**

| Tệp | Phạm vi đã đọc | Nội dung trích xuất |
|-----|----------------|---------------------|
| `/data/phubn/chipyard/document/StoreController/Queue2_GemminiCmd.sv` | 1–278 (toàn bộ) | Danh sách cổng sv:59–168; thanh ghi `wrap`/`wrap_1`/`maybe_full` sv:171–173; `ptr_match`/`empty`/`full` sv:174–176; `do_enq`/`do_deq` sv:177–178; cập nhật con trỏ sv:186–189; cập nhật `maybe_full` sv:190–191; instance `ram_2x274 ram_ext` sv:214–223; `io_enq_ready = ~full` sv:224; `io_deq_valid = ~empty` sv:225; giải nén `_ram_ext_R0_data` sv:226–276 |
| `/data/phubn/chipyard/document/StoreController/ram_2x274.sv` | 1–35 (toàn bộ) | Cổng `R0_addr/R0_en/R0_clk/R0_data[273:0]`, `W0_addr/W0_en/W0_clk/W0_data[273:0]` (dòng 4–11); `Memory[0:1]` rộng 274 bit (dòng 14); ghi đồng bộ theo `posedge W0_clk` (dòng 15–17); đọc tổ hợp `assign R0_data = R0_en ? Memory[R0_addr] : 274'bx` (dòng 33) |

**Đối chiếu bổ sung:** `document/3C8G_32x32_fixedpoint_ndyn_062826/Queue2_GemminiCmd.sv` và `ram_2x274.sv` — `diff` cho kết quả **giống hệt** bản trong `document/StoreController/`, xác nhận nhãn "build 3C8G" trong Legend là đúng và mọi số dòng `sv:NN` được trích dẫn đều hợp lệ trên cả hai bản.

---

## Findings (5)

| # | Mức | Loại | Phần tử | Vấn đề | Cách sửa | Xử lý |
|---|-----|------|---------|--------|----------|-------|
| 1 | Minor | citation | `q_legend` — câu "Pointer and control colours follow the reference diagram Queue8_GemminiCmd_Diagram.drawio" | Tệp tham chiếu được nêu bằng tên trần, không kèm đường dẫn. Thực tế tệp nằm ở `/data/phubn/chipyard/loadcontroller/Queue8_GemminiCmd_Diagram.drawio`, tức **ngoài** bộ tài liệu `document/StoreController/`. Kỹ sư đọc sơ đồ trong bộ tài liệu StoreController sẽ tìm trong cùng thư mục và không thấy tệp. (Nội dung khẳng định là ĐÚNG: đã đối chiếu bảng màu — `#ffe6cc` enq_ctrl, `#c8e6c9` status, `#fff9c4` deq_ctrl, `#b3e5fc` enq_ptr, `#ffccbc` deq_ptr, `#e1bee7` ram, `#f8cecc` clock/reset — trùng khớp hoàn toàn với sơ đồ Queue8.) | Ghi rõ đường dẫn tương đối: `loadcontroller/Queue8_GemminiCmd_Diagram.drawio`, hoặc lược bỏ câu này vì nó không mang thông tin kỹ thuật về RTL. | CHƯA SỬA — chờ áp dụng |
| 2 | Minor | readability | `q_legend` — cụm "so the three peer blocks stay visually distinct" | Cụm "three peer blocks" không xác định rõ đối tượng: người đọc không biết ba khối nào (ba khối điều khiển Enqueue/Status/Dequeue, hay ba khối con trỏ/bộ nhớ, hay ba sơ đồ cùng bộ). Câu chú giải nằm ngay dưới dòng bảng màu nên dễ bị hiểu sai thành quy ước phân loại khối. | Viết rõ đối tượng, ví dụ: "…để ba khối điều khiển Enqueue / Status / Dequeue phân biệt được bằng màu". | CHƯA SỬA — chờ áp dụng |
| 3 | Minor | readability | `out_deq_bits` (x=1480, y=665, 160×80, fontSize=15, bold) | Dòng `(274-bit GemminiCmd)` đo được ≈160,0 px bề rộng trong khi vùng chữ khả dụng chỉ ≈156,0 px (160 − 4 px padding). Chuỗi sẽ tự xuống dòng, đẩy chữ `GemminiCmd)` xuống dòng thứ ba. Không tràn theo chiều cao (cần ≈60,8 px / có 80 px) nên không mất chữ, chỉ gây ngắt dòng xấu ở hộp cổng ra. | Nới bề rộng hộp lên 180–190 px, hoặc hạ `fontSize` xuống 14, hoặc chủ động tách nhãn thành `io_deq_bits_*` / `274-bit GemminiCmd` (bỏ dấu ngoặc). | CHƯA SỬA — chờ áp dụng |
| 4 | Minor | readability | `q_legend` (x=330, y=800, 1040×150) đặt bên trong `boundary` (x=280, y=70, 1140×920) | Hộp Legend/RTL-note nằm lọt hoàn toàn trong khung ranh giới module `Queue2_GemminiCmd`, ở vị trí một khối con. Nền xám `#fafafa` và tiêu đề "Legend" giúp phân biệt, nhưng về bố cục vẫn có thể bị đọc nhầm là một khối phần cứng thứ tư bên trong module. Trang có `pageHeight=1200` trong khi biên dưới của khung mới ở y=990, còn dư chỗ. | Hạ hộp Legend (và `q_legend_title`) xuống dưới khung, ví dụ `y=1010`, để tách hẳn phần chú giải khỏi vùng biểu diễn phần cứng. | CHƯA SỬA — chờ áp dụng |
| 5 | Minor | citation | `q_legend` — dòng "RTL: Queue2_GemminiCmd.sv, build 3C8G — …" | Danh mục nguồn RTL chỉ liệt kê `Queue2_GemminiCmd.sv`, trong khi phát biểu "sync write, combinational read" ở khối `ram` bắt nguồn từ tệp thứ hai là `ram_2x274.sv` (ghi đồng bộ dòng 15–17, đọc tổ hợp dòng 33). Người đọc muốn kiểm chứng hành vi bộ nhớ không có đầu mối tệp. | Bổ sung vào dòng RTL: `ram_2x274.sv: ghi đồng bộ 15-17, đọc tổ hợp 33`. | CHƯA SỬA — chờ áp dụng |

**Không có finding mức Critical hoặc Major. Không có finding loại `rtl-fact` và `xml`.**

---

## Đã kiểm và KHÔNG phát hiện lỗi

### 1. Tính đúng đắn của mọi nhãn khối so với RTL (rtl-fact: 0 lỗi)

| Phần tử trên sơ đồ | Nhãn hiển thị | Đối chiếu RTL | Kết luận |
|--------------------|---------------|---------------|----------|
| `title` | "Queue2_GemminiCmd — 2-entry FIFO (274-bit GemminiCmd)" | `Memory[0:1]` (ram sv:14) → 2 phần tử; `[273:0]` → 274 bit. Cộng bề rộng các trường enq: inst 32 + rs1 64 + rs2 64 + status 105 + rob_id_valid 1 + rob_id_bits 6 + from_matmul_fsm 1 + from_conv_fsm 1 = **274** | ĐÚNG |
| `boundary` | "Queue2_GemminiCmd" | Tên module sv:59 | ĐÚNG |
| `enq_ctrl` | "Enqueue Control / Accept when not full / Trigger RAM write" | `do_enq = ~full & io_enq_valid` sv:177; `.W0_en(do_enq)` sv:220 | ĐÚNG |
| `status` | "Status Flags / empty, full from pointer match and maybe_full / Drive enq.ready, deq.valid" | `ptr_match = wrap == wrap_1` sv:174; `empty = ptr_match & ~maybe_full` sv:175; `full = ptr_match & maybe_full` sv:176; `io_enq_ready = ~full` sv:224; `io_deq_valid = ~empty` sv:225 | ĐÚNG |
| `deq_ctrl` | "Dequeue Control / Release when not empty / Advance read pointer" | `do_deq = io_deq_ready & ~empty` sv:178; `if (do_deq) wrap_1 <= wrap_1 - 1'h1` sv:188–189 | ĐÚNG |
| `enq_ptr` | "Enqueue Pointer / wrap / 1-bit, toggles per write" | `reg wrap;` sv:171 (không có khai báo `[hi:lo]` ⇒ 1 bit); `.W0_addr(wrap)` sv:219 xác nhận đây là con trỏ **ghi**; `wrap <= wrap - 1'h1` trên 1 bit là phép đảo trạng thái | ĐÚNG (không bị đảo vai trò với `wrap_1`) |
| `deq_ptr` | "Dequeue Pointer / wrap_1 / 1-bit, toggles per read" | `reg wrap_1;` sv:172; `.R0_addr(wrap_1)` sv:215 xác nhận đây là con trỏ **đọc**; `wrap_1 <= wrap_1 - 1'h1` sv:189 | ĐÚNG |
| `ram` | "ram_2x274 / Storage array, 2 entries × 274 bits / sync write, combinational read" | Tên module `ram_2x274` (ram sv:3); `reg [273:0] Memory[0:1]` (ram sv:14); ghi trong `always @(posedge W0_clk)` (ram sv:15–17) ⇒ ghi đồng bộ; `assign R0_data = R0_en ? Memory[R0_addr] : 274'bx` (ram sv:33) ⇒ đọc tổ hợp | ĐÚNG cả bốn khẳng định |

### 2. Hộp cổng vào/ra — mọi tên tín hiệu đều tồn tại và đúng chính tả

`clock & reset` (sv:60–61), `io_enq_valid` (sv:63), `io_enq_ready` (sv:62), `io_deq_ready` (sv:115), `io_deq_valid` (sv:116), `io_enq_bits_*` (sv:64–114), `io_deq_bits_*` (sv:117–167). Không có tên tín hiệu bịa đặt.

Chú thích trong `in_enq_bits` — "inst, rs1, rs2, status, rob_id, fsm source" — khớp đúng sáu nhóm trường của bản ghi 274 bit: `cmd_inst_*` (bit 0–31), `cmd_rs1` (32–95), `cmd_rs2` (96–159), `cmd_status_*` (160–264), `rob_id_valid/bits` (265–271), `from_matmul_fsm`/`from_conv_fsm` (272–273) — kiểm chứng bằng các lệnh gán sv:226–276.

### 3. Toàn bộ 18 edge — nguồn, đích và nhãn

| Edge | Nhãn | RTL | Kết luận |
|------|------|-----|----------|
| `e_clk` | (không nhãn) | `clock`, `reset` sv:60–61 | ĐÚNG |
| `e_enq_valid` | (không nhãn) | `io_enq_valid` → `do_enq` sv:177 | ĐÚNG |
| `bus_full` | `full` | `do_enq = ~full & …` sv:177 | ĐÚNG chiều status → enq_ctrl |
| `bus_do_enq_ptr` | `do_enq` | `if (do_enq) wrap <= …` sv:186–187 | ĐÚNG |
| `bus_do_enq_stat` | `do_enq` | `maybe_full <= do_enq` sv:190–191 | ĐÚNG |
| `bus_enqptr_stat` | `wrap` | `ptr_match = wrap == wrap_1` sv:174 | ĐÚNG |
| `bus_enqptr_ram` | `write addr` | `.W0_addr(wrap)` sv:219 | ĐÚNG |
| `e_w0en` | `W0_en` | `.W0_en(do_enq)` sv:220 | ĐÚNG |
| `bus_enq_bits_ram` | `W0_data[273:0]` | `.W0_data({…})` sv:222; cổng `W0_data[273:0]` ram sv:11 | ĐÚNG cả tên lẫn dải bit |
| `e_deq_ready` | (không nhãn) | `io_deq_ready` → `do_deq` sv:178 | ĐÚNG |
| `bus_empty` | `empty` | `do_deq = … & ~empty` sv:178 | ĐÚNG |
| `bus_do_deq_ptr` | `do_deq` | sv:188–189 | ĐÚNG |
| `bus_do_deq_stat` | `do_deq` | sv:190–191 | ĐÚNG |
| `bus_deqptr_stat` | `wrap_1` | sv:174 | ĐÚNG |
| `bus_deqptr_ram` | `read addr` | `.R0_addr(wrap_1)` sv:215 | ĐÚNG |
| `bus_ram_deq_bits` | `R0_data[273:0]` | `_ram_ext_R0_data` sv:170, cổng `R0_data[273:0]` ram sv:7 | ĐÚNG |
| `e_enq_ready` | `not full` | `io_enq_ready = ~full` sv:224 | ĐÚNG |
| `e_deq_valid` | `not empty` | `io_deq_valid = ~empty` sv:225 | ĐÚNG |

Quy ước độ dày mũi tên đã được sửa so với vòng kiểm trước: chỉ còn hai edge dùng `shape=flexArrow` là `bus_enq_bits_ram` và `bus_ram_deq_bits` (bus 274 bit thực sự); mười edge tín hiệu 1 bit đã chuyển sang `edgeStyle=orthogonalEdgeStyle;strokeWidth=2`. Finding số 1 của vòng `relan2` xem như đã khắc phục.

### 4. Kiểm chứng từng trích dẫn `sv:NN` xuất hiện trên sơ đồ (đều nằm ở Legend)

| Trích dẫn | Nội dung tuyên bố | Dòng thực tế | Kết luận |
|-----------|-------------------|--------------|----------|
| `sv:171-173` | "pointers and maybe_full" | 171 `reg wrap;`, 172 `reg wrap_1;`, 173 `reg maybe_full;` | CHÍNH XÁC |
| `sv:174-176` | "empty/full" | 174 `ptr_match`, 175 `empty`, 176 `full` | CHÍNH XÁC (dải bao gồm cả `ptr_match` là đầu vào trực tiếp của hai cờ) |
| `sv:177-178` | "do_enq/do_deq" | 177 `do_enq`, 178 `do_deq` | CHÍNH XÁC |
| `sv:186-189` | "pointer update" | 186–187 cập nhật `wrap`, 188–189 cập nhật `wrap_1` | CHÍNH XÁC |
| `sv:214-223` | "RAM instance" | 214 `ram_2x274 ram_ext (` … 223 `);` | CHÍNH XÁC |
| `sv:216` | "RAM read enable is tied high" | 216 `.R0_en (1'h1),` | CHÍNH XÁC |

Ba ghi chú còn lại trong Legend cũng đúng: (a) "depth 2 makes both pointers 1 bit wide, so each simply toggles" — đúng, cả `wrap` và `wrap_1` đều khai báo 1 bit; (b) "The stored word keeps rob_id and the FSM-source flags, not only the RoCC command" — đúng, bit 265–273 chứa `rob_id_valid/bits`, `from_matmul_fsm`, `from_conv_fsm`; (c) nhãn "build 3C8G" — đúng, đã `diff` xác nhận hai tệp RTL trùng khớp bit-for-bit với bản trong `document/3C8G_32x32_fixedpoint_ndyn_062826/`.

### 5. Sức khoẻ XML / kết xuất (xml: 0 lỗi)

- 37 `mxCell`, **không có id trùng lặp**.
- 18 edge, **tất cả đều có `source=` và `target=` trỏ tới id vertex có thật** (đã liệt kê đầy đủ ở mục 3); không có edge treo hoặc chỉ có `sourcePoint`/`targetPoint`.
- **Không có bất kỳ trích dẫn `.scala` nào** trên sơ đồ — tuân thủ quy tắc dự án (đã grep toàn tệp, kết quả rỗng).
- **Có Legend**: `q_legend` + tiêu đề `q_legend_title`, kèm bảng màu và khối ghi chú RTL.
- **`fontFamily=Helvetica` hiện diện ở toàn bộ 35/35 cell có thuộc tính `style`** (hai cell còn lại là `id="0"` và `id="1"` — cell gốc/lớp của drawio, theo định nghĩa không có style).
- Cấu trúc `mxfile → diagram → mxGraphModel → root` hợp lệ, không có thẻ hở.

### 6. Vừa khít chữ và chồng lấn (readability)

Đo bằng bảng bề rộng ký tự Helvetica/Helvetica-Bold (AFM), chiều cao dòng 1,35×fontSize, trừ 4 px padding và `spacingLeft`/`spacingTop` theo style:

| Hộp | Kích thước | fontSize | Bề rộng chữ rộng nhất | Chiều cao cần | Kết luận |
|-----|-----------|----------|----------------------|---------------|----------|
| `title` | 1000×40 | 26 | 757,0 / 996 | 35,1 / 40 | VỪA |
| `enq_ctrl` | 250×130 | 16 | 156,5 / 246 | 86,4 / 130 | VỪA, còn dư rộng rãi |
| `status` | 280×130 | 16 | 198,3 / 276 | 108,0 / 130 | VỪA |
| `deq_ctrl` | 250×130 | 16 | 186,7 / 246 | 86,4 / 130 | VỪA |
| `enq_ptr` | 250×130 | 16 | 170,7 / 246 | 86,4 / 130 | VỪA |
| `deq_ptr` | 250×130 | 16 | 167,2 / 246 | 86,4 / 130 | VỪA |
| `ram` | 920×110 | 17 | 271,7 / 916 | 91,8 / 110 | VỪA |
| `in_enq_bits` | 160×100 | 13 | 138,7 / 156 | 70,2 / 100 | VỪA (không xuống dòng ngoài ý muốn) |
| 5 hộp cổng 1 dòng | 160×40 | 16 | ≤103,2 / 156 | 21,6 / 40 | VỪA |
| `out_deq_bits` | 160×80 | 15 | 160,0 / 156 | 60,8 / 80 | **Xuống dòng — Finding #3** |
| `q_legend` | 1040×150 | 12 | 1073,1 / 1026 (dòng bảng màu) | 121,2 / 150 (6 dòng sau khi tự ngắt, đã tính `spacingTop=24`) | VỪA về chiều cao, không mất chữ; dòng bảng màu tự ngắt một lần ở vị trí chấp nhận được |

- **Chồng lấn:** chỉ có chồng lấn CÓ CHỦ Ý — `boundary` bao 7 khối con và hộp Legend; `q_legend_title` nằm trong `q_legend` (đã bù bằng `spacingTop=24` nên phần thân không đè lên tiêu đề). **Không có chồng lấn ngoài ý muốn giữa hai khối bất kỳ.**
- **Biên trang:** toạ độ lớn nhất x=1640, y=990 so với `pageWidth=1700`, `pageHeight=1200` — toàn bộ nội dung nằm trong trang.
- **Mức cô đọng:** bảy khối chức năng đều ở dạng 2–3 dòng từ khoá (dài nhất 26 ký tự/dòng), đạt yêu cầu "keyword style"; không khối nào còn liệt kê biểu thức logic đầy đủ hay danh sách thanh ghi/trường.

---

## Kết luận

**(a) Về tính đúng đắn kỹ thuật:** Sơ đồ **ĐÚNG hoàn toàn so với RTL**. Không phát hiện bất kỳ phát biểu sai hoặc gây hiểu nhầm nào: tên module (`Queue2_GemminiCmd`, `ram_2x274`), tên thanh ghi (`wrap`, `wrap_1`, `maybe_full`), tên tín hiệu nội bộ (`full`, `empty`, `do_enq`, `do_deq`), tên cổng RAM (`W0_en`, `W0_data[273:0]`, `R0_data[273:0]`, địa chỉ ghi/đọc) và tên cổng module (`io_enq_*`, `io_deq_*`) đều tồn tại và được gán đúng vai trò. Đặc biệt, cặp con trỏ dễ bị hoán đổi `wrap`/`wrap_1` được gán **đúng chiều** (ghi/đọc). Chiều sâu 2, bề rộng 274 bit, ghi đồng bộ – đọc tổ hợp đều khớp RTL. Toàn bộ 6 trích dẫn `sv:NN` trong Legend đều trỏ đúng dòng.

**(b) Về khả năng đọc và độ gọn:** Sơ đồ **đạt yêu cầu cho bộ tài liệu chính thức**. Không có hộp nào bị tràn hay cắt chữ, không có chồng lấn ngoài ý muốn, nội dung nằm trọn trong trang, các khối đã ở dạng từ khoá đúng chủ trương "chi tiết nằm ở tài liệu văn bản". Điểm trừ duy nhất về hiển thị là hộp `out_deq_bits` bị xuống dòng thừa (lệch 4 px, Finding #3) và vị trí đặt Legend bên trong khung module (Finding #4) — cả hai đều thuần tuý thẩm mỹ, không làm mất hoặc sai thông tin.

**Tổng kết:** 5 finding, **toàn bộ ở mức Minor**; 0 Critical, 0 Major; 0 lỗi sự thật RTL; 0 lỗi XML. Sơ đồ có thể đưa vào bộ tài liệu ngay ở trạng thái hiện tại; năm mục trên nên được áp dụng ở lượt biên tập kế tiếp để hoàn thiện phần chú giải và bố cục.

*Ghi chú phạm vi: báo cáo này chỉ đọc và đối chiếu, KHÔNG chỉnh sửa tệp `.drawio`.*
