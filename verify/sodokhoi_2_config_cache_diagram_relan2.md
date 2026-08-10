# Tái kiểm lần 2: sodokhoi_2_config_cache.drawio

**Ngày kiểm:** 2026-08-04
**RTL đối chiếu:**
- `StoreController.sv` — đọc trực tiếp `sv:150-399` (khai báo cổng ra `sv:150-180`, wire
  `_cmd_q_io_deq_*` `sv:185-189`, 14 thanh ghi `sv:190-208`, wire dẫn xuất `sv:209-239`,
  khối `always @(posedge clock)` gồm reset `sv:275-295`, cập nhật FSM `sv:296-308`, bốn
  điều kiện latch `sv:309-331`, cập nhật bộ đếm `sv:332-349`, `ENABLE_INITIAL_REG_`
  `sv:352-389`) và `sv:495-533` (instance `cmd_tracker` `sv:500-512`, toàn bộ `assign`
  cổng ra `sv:513-532`).
- Đối chứng quy ước loạt sơ đồ (đọc màu + nhãn hộp IN/OUT bằng script):
  `sodokhoi_1_command_decode_classify.drawio`, `sodokhoi_3_control_fsm.drawio`,
  `sodokhoi_4_dma_request_gen.drawio`, `sodokhoi_5_dma_command_tracker.drawio`.
- Sơ đồ kiểm: `sodokhoi_2_config_cache.drawio` — đọc toàn bộ 139 dòng XML (28 vertex,
  9 edge, tổng 39 mxCell).

## Trạng thái các finding lần 1

| # lần 1 | Mức | Đã xử lý đúng? | Ghi chú |
|---|---|---|---|
| 1 | Critical | **MỘT PHẦN** | Hộp `OUT_evt` + edge `E6` đã có; nội dung ĐÚNG RTL (cổng khai báo `sv:179`, `assign io_counter_event_signal_13 = \|pool_stride;` `sv:531`); edge `E6` stroke `#36393d` = màu Khối 2, đúng quy tắc 4. **Nhưng màu hộp SAI** và ghi chú lý do trong hộp là thông tin sai sự thật — xem finding mới **N1**. |
| 2 | Critical | **ĐÚNG** | `subtitle` nay ghi "4 nhóm điều kiện riêng biệt (sv:309, 315, 321, 326)". Tự kiểm RTL: đúng 4 câu `if` độc lập cùng cấp tại `sv:309`, `sv:315`, `sv:321`, `sv:326`. |
| 3 | Critical | **ĐÚNG** | `P1` Nhóm C ghi "chỉ khi (rs1[5:4] \| rs1[7:6]) ≠ 0 (sv:321)" + câu chú thích "điều kiện lấy từ TRƯỜNG … KHÔNG phải giá trị thanh ghi"; Nhóm D ghi "chỉ khi rs1[5:4] ≠ 0 (sv:326)". Khớp RTL `sv:321` `\|{_cmd_q_io_deq_bits_cmd_rs1[5:4], _cmd_q_io_deq_bits_cmd_rs1[7:6]}` và `sv:326` `\|(_cmd_q_io_deq_bits_cmd_rs1[5:4])` (dạng viết trong hình tương đương logic). |
| 4 | Critical | **ĐÚNG** | `OUT_dma` ghi "`stride[39:0]` … dùng cho CẢ nhánh tuyến tính và nhánh pooling/1D của `io_dma_req_bits_vaddr` (sv:514); KHÔNG dùng khi `dst_is_spad==1` — khi đó bước địa chỉ lấy từ `rs1[63:32]`". Khớp `sv:514` từng nhánh một. |
| 5 | Major | **ĐÚNG** | `OUT_cfg` đã tách thành `OUT_fsm` (`#ffe6cc`/`#d79b00`) và `OUT_dma` (`#e1d5e7`/`#9673a6`) — đúng quy tắc 2 (màu khối ĐÍCH). Kiểm chứng độc lập phần "SỬA‑KHÁC" (12 thanh ghi cho Khối 4): **đúng** — `sodokhoi_4_dma_request_gen.drawio` hộp `IN_cfg` liệt kê đúng 12 thanh ghi đó, và `sodokhoi_5` hộp `IN_dmagen` quy `io_alloc_bits_bytes_to_read` (`sv:506`) cho Khối 4, nên `pool_porows/pocols` (`sv:506`) và `pool_orows/ocols` (`sv:224, 520`) thuộc Khối 4 là nhất quán. `OUT_fsm` 6 thanh ghi pooling khớp `IN_cfg` của `sodokhoi_3`. |
| 6 | Minor | **ĐÚNG** | `stride[39:0] ← {8'h0, rs2[31:0]} (sv:310) — 8 bit cao luôn bằng 0` — khớp `sv:310`. |
| 7 | Minor | **ĐÚNG** | `activation[2:0] ← {1'h0, rs1[3:2]} (sv:311) — bit [2] hằng 0` — khớp `sv:311`; `OUT_dma` ghi `activation[2:0] (sv:192) → io_dma_req_bits_acc_act (sv:522)` khớp `sv:522`. |
| 8 | Minor | **ĐÚNG (còn dải neo rộng)** | Mọi tín hiệu ở `IN_dec/IN_fsm/IN_pay/D1/P1/OUT_*` đều có neo `sv:`; chú thích `P1` nay là "đặt về 0 khi reset — sv:277-290; điều kiện latch — sv:309-331". Ba dải neo bao lấn sang thanh ghi của Khối 3 — xem **N4**. |
| 9 | Minor | **ĐÚNG** | `IN_pay`, `D1`, `E2`, `E2b` dùng `_cmd_q_io_deq_valid (sv:185)`, `_cmd_q_io_deq_bits_cmd_rs1[63:0] (sv:187)`, `_cmd_q_io_deq_bits_cmd_rs2[63:0] (sv:188)`; không còn cú pháp chấm kiểu Chisel. Khớp khai báo `sv:185-188` và trùng cách viết của `sodokhoi_4` (`IN_q`). |
| 10 | Minor | **ĐÚNG (kèm hệ quả bố cục)** | `E5` đã tách thành `E5a` (6 tín hiệu → `OUT_fsm`) và `E5b` (12 tín hiệu → `OUT_dma`), mọi tín hiệu có độ rộng bit. Hệ quả: nhãn quá dài so với chiều dài edge — xem **N3**. |
| 11 | Minor | **ĐÚNG** | Hộp `P_hold` (400,330,220×76) tồn tại, `E4` nay `D1 → P_hold`, `strokeColor=#36393d`, `fontColor=#a50e0e` (nhánh Sai) — đúng quy tắc 4 và 5. |

**Tổng kết lần 1:** 10/11 xử lý đúng hoàn toàn; 1/11 (#1) xử lý đúng nội dung nhưng sai
màu hộp. Không có finding lần 1 nào bị bỏ sót nội dung; không có finding nào bị bác bỏ
sai căn cứ.

## Finding MỚI (7)

| # | Mức | Loại | Phần tử | Vấn đề | Cách sửa đúng |
|---|---|---|---|---|---|
| N1 | **Major** | color-block | `OUT_evt` (fill `#bac8d3`, stroke `#23445d`) + ghi chú trong hộp + `lg_lb_grey` | `assign io_counter_event_signal_13 = \|pool_stride;` (`sv:531`) chỉ có **MỘT** khối nội bộ lái (Khối 2 — Config cache). Quy tắc 2 quy định "cổng ra ngoài do MỘT khối lái thì tô màu khối đó, do ≥2 khối lái thì xám" ⇒ phải tô `#cdeb8b`/`#36393d`, không phải xám. Ghi chú trong hộp ("tô xám theo cách xử lý thống nhất của nhóm signal_11..14") và lời biện minh của người sửa ("đồng bộ `sodokhoi_3` `OUT_cnt`") **sai sự thật**: `sodokhoi_3_control_fsm.drawio` hộp `OUT_cnt` tô `#ffe6cc`/`#d79b00` (màu Khối 3) kèm ghi chú "Hai cổng này CHỈ do Khối 3 lái … nên tô màu Khối 3" — tức `sodokhoi_3` áp dụng đúng quy tắc 2 chứ không tô xám. Xám trong loạt sơ đồ chỉ dùng cho cổng ≥2 khối lái (`sodokhoi_5` `OUT_busy`: `io_busy = _cmd_q_io_deq_valid \| _cmd_tracker_io_busy`, `sv:528`) hoặc cho `sodokhoi_4` `OUT_evt` — trường hợp `sodokhoi_4` cũng sai cùng kiểu, nhưng không thể lấy một file sai làm chuẩn. | Đổi `OUT_evt` sang `fillColor=#cdeb8b; strokeColor=#36393d`; viết lại ghi chú theo mẫu `sodokhoi_3` `OUT_cnt`: "Cổng này CHỈ do Khối 2 lái (biểu thức thuần `pool_stride`, sv:531) nên tô màu Khối 2; các cổng `signal_11/12` do Khối 3 (sv:529-530), `signal_14` do Khối 4 (sv:532)". Sửa `lg_lb_grey` thành mục chú giải đúng ngữ nghĩa (xám = cổng ra ≥2 khối cùng lái) hoặc bỏ mục xám nếu không còn hộp xám nào. |
| N2 | Minor | layout | `P1` × `lg_lb_dec` | **Chồng lấn hình học do lần sửa gây ra**: `P1` được mở rộng thành (660,125,480×400) ⇒ cạnh dưới `y=525`; `lg_lb_dec` ở (126,524,900×22) ⇒ cạnh trên `y=524`. Vùng giao 366×1 px (x∈[660,1026], y∈[524,525]). Trước lần sửa `P1` thấp hơn nên không đụng chú giải. | Hạ khối chú giải xuống (`lg_title` `y=500 → 545`, các dòng còn lại +45) hoặc giảm `P1.height` còn 380. Cần chừa ≥20 px giữa `P1` và dòng chú giải đầu tiên. |
| N3 | Minor | layout | `E5a`, `E5b`, `E6` | Khe giữa `P1` (mép phải `x=1140`) và cột OUTPUT (mép trái `x=1200`) chỉ còn **60 px**, trong khi nhãn ba edge dài 3–4 dòng, mỗi dòng 35–48 ký tự ở `fontSize=10` (bề rộng thực ≈230–290 px) và đều đặt `labelBackgroundColor=#FFFFFF`. Nhãn sẽ tràn và **che trắng** phần nội dung của `P1` cũng như mép trái `OUT_fsm`/`OUT_dma`/`OUT_evt` khi render. Đây là hệ quả trực tiếp của việc dời cột OUTPUT về `x=1200` và tách `E5`. | Dời cột OUTPUT sang `x≥1340` (hoặc thu `P1.width` còn 420) để khe ≥200 px; hoặc rút gọn nhãn edge còn tên nhóm ("6 thanh ghi pooling", "12 thanh ghi cấu hình") và giữ chi tiết độ rộng bit trong hộp `OUT_*` (đã có đủ), kèm `verticalAlign`/offset nhãn để không đè hộp. |
| N4 | Minor | rtl-fact | `P1` — tiêu đề và chú thích dải dòng | Ba dải neo bao lấn sang thanh ghi **không thuộc** Khối 2: (a) "12 thanh ghi cấu hình (sv:191-204)" — dải này còn chứa `row_counter` (`sv:194`) và `block_counter` (`sv:195`), là bộ đếm của Khối 3 (`sodokhoi_4` `IN_fsm` liệt kê đúng như vậy); (b) "đặt về 0 khi reset — sv:277-290" chứa `sv:280-281` (reset `row_counter`/`block_counter`); (c) "điều kiện latch — sv:309-331" chứa `sv:317-320` (cập nhật `row_counter`/`block_counter` với điều kiện `_last_row_T_30 & ~(\|pool_stride)`, hoàn toàn không phải đường latch cấu hình). | Ghi dải rời rạc, chính xác: khai báo `sv:191-193, 196-204`; reset `sv:277-279, 282-290`; điều kiện latch `sv:309-316, 321-331`. |
| N5 | Nit | layout | `hdr_proc` | Tiêu đề cột "KHỐI XỬ LÝ" đặt tại `x=440`, nhưng sau lần sửa cột xử lý bắt đầu ở `x=400` (`P_hold`) và `x=410` (`D1`) ⇒ tiêu đề cột không phủ hết cột. | Đặt `hdr_proc` `x=400`, `width=740`. |
| N6 | Nit | xml | (thiếu hộp INPUT) | Khối 2 là logic tuần tự và cả `subtitle` lẫn `P1` đều dẫn chiếu reset (`sv:277-290`), nhưng không có hộp INPUT cho `clock`/`reset`. `sodokhoi_5_dma_command_tracker.drawio` có hộp `IN_clk` (`#fff2cc`/`#d6b656`) cho đúng cặp tín hiệu này. Không phải lỗi mới (lần 1 cũng thiếu, `sodokhoi_3` cũng thiếu) — ghi nhận để đồng bộ loạt sơ đồ. | Thêm hộp `IN_clk` "Cổng vào ngoài module — clock, reset (sv:274-275)" màu `#fff2cc`/`#d6b656`, edge stroke `#d6b656` tới `P1`. |
| N7 | Nit | xml | `lg_sw_dec`, `lg_sw_fsm`, `lg_sw_inq`, `lg_sw_dma`, `lg_sw_cfg`, `lg_sw_grey` | Sáu ô màu chú giải không có `fontFamily=Helvetica` (quy tắc 8 viết "ở mọi cell"). Các ô này không chứa văn bản nên không ảnh hưởng hiển thị; `sodokhoi_3`/`sodokhoi_4` cũng vậy, còn `sodokhoi_1`/`sodokhoi_5` thì có đủ. Không phải lỗi mới. | Bổ sung `fontFamily=Helvetica;` vào style 6 ô cho đồng bộ toàn loạt. |

## Kiểm tra chồng lấn hộp

Đã so sánh vét cạn `mxGeometry` của **toàn bộ 28 vertex** (C(28,2) = 378 cặp). Kết quả:

| Cặp | Hộp A (x₀,x₁ / y₀,y₁) | Hộp B (x₀,x₁ / y₀,y₁) | Vùng giao |
|---|---|---|---|
| `P1` × `lg_lb_dec` | x[660, 1140] / y[125, **525**] | x[126, 1026] / y[**524**, 546] | **366 × 1 px** (finding N2) |

Các cặp còn lại: **không có cặp nào chồng lấn**. Các khoảng cách tới hạn đã kiểm:
`D1` y[150,270] ↔ `P_hold` y[330,406] (cách 60 px); `P_hold` x[400,620] ↔ `P1` x[660,1140]
(cách 40 px); `OUT_fsm` y[125,265] ↔ `OUT_dma` y[285,535] (cách 20 px); `OUT_dma`
y[285,535] ↔ `OUT_evt` y[555,675] (cách 20 px); `IN_pay` y kết thúc 386 ↔ `lg_title`
y bắt đầu 500. Đường đi edge cũng đã kiểm: waypoint của `E6` tại `x=1170` nằm trong khe
1140–1200 nên không xuyên qua `OUT_dma`; waypoint của `E2b` tại `y=440` nằm dưới
`P_hold` (đáy 406) nên không xuyên qua `P_hold`.

## Kiểm tra bắt buộc

```
cells: 39 dup: [] missing: []
grep -c scala sodokhoi_2_config_cache.drawio  →  0
```
- Quy tắc 6: 9/9 edge (`E1a, E1b, E2, E2b, E3, E4, E5a, E5b, E6`) đều có `source=`/`target=`
  trỏ id có thật.
- Quy tắc 4 (màu bus): `E1a` `#10739e` (Khối 1), `E1b` `#d79b00` (Khối 3), `E2`/`E2b`
  `#6c8ebf` (Khối 6), `E3`/`E4`/`E5a`/`E5b`/`E6` `#36393d` (Khối 2) — **9/9 đúng màu khối
  nguồn**.
- Quy tắc 5: `E3` `fontColor=#2d7600` (nhánh Đúng), `E4` `fontColor=#a50e0e` (nhánh Sai) —
  đúng.
- Quy tắc 1/3 (màu hộp INPUT và hộp xử lý): `IN_dec` `#b1ddf0`/`#10739e`, `IN_fsm`
  `#ffe6cc`/`#d79b00`, `IN_pay` `#dae8fc`/`#6c8ebf`, `D1`/`P1`/`P_hold`/`hdr_proc`
  `#cdeb8b`/`#36393d` — đúng.
- Quy tắc 2 (màu hộp OUTPUT): `OUT_fsm`, `OUT_dma` đúng; `OUT_evt` **sai** (N1).
- Quy tắc 9: toàn bộ văn bản tiếng Việt, văn phong kỹ thuật; tên tín hiệu giữ tiếng Anh —
  đạt.

## Kết luận

**Còn 0 Critical + 1 Major** (N1 — `OUT_evt` tô xám trái quy tắc 2, kèm hai đoạn ghi chú
sai sự thật trong hộp và trong chú giải).

Ngoài ra còn 3 Minor (N2 chồng lấn `P1` × `lg_lb_dec` 366×1 px; N3 nhãn `E5a/E5b/E6` tràn
do khe cột OUTPUT chỉ 60 px; N4 ba dải neo `sv:` bao lấn sang `row_counter`/`block_counter`
của Khối 3) và 3 Nit (N5 lệch `hdr_proc`, N6 thiếu hộp `clock/reset`, N7 6 ô chú giải
thiếu `fontFamily`).

Toàn bộ nội dung kỹ thuật đối chiếu RTL — 12 phép trích bit-field (`sv:310-330`), độ rộng
12 thanh ghi (`sv:191-193, 196-204`), 4 điều kiện latch (`sv:309/315/321/326`), sentinel
`32'hFFFFFFFF` (`sv:315`), phạm vi dùng `stride` (`sv:514`), danh sách khối đích Khối 3 /
Khối 4, và đường ra `io_counter_event_signal_13` (`sv:179, 531`) — đều **ĐÚNG**. Sau khi
sửa N1 và N2, sơ đồ đủ điều kiện đưa vào báo cáo.

## Lần sửa 3 (hoàn thiện) — 2026-08-04

**RTL đối chiếu bổ sung trong lần này:** `StoreController.sv:65-66` (cổng `clock`, `reset`),
`sv:177-180` (khai báo bốn cổng `io_counter_event_signal_11..14`), `sv:185-208` (wire/thanh
ghi), `sv:209-239` (wire dẫn xuất), `sv:274-350` (khối tuần tự), `sv:500-532` (instance
`cmd_tracker` và toàn bộ `assign` cổng ra).

### A. Áp quy ước màu bản chốt (R1-R9)

| Phần tử | Trước | Sau | Căn cứ |
|---|---|---|---|
| `OUT_evt` | `#bac8d3`/`#23445d` (xám) | `#cdeb8b`/`#36393d` | **R3** — `assign io_counter_event_signal_13 = \|pool_stride;` (`sv:531`) chỉ do Khối 2 lái; cổng khai báo `sv:179`. Ghi chú trong hộp đã viết lại, bỏ câu "tô xám theo cách xử lý thống nhất của nhóm signal_11..14" (sai sự thật), thay bằng nêu rõ `signal_11/12` do Khối 3 (`sv:529-530`), `signal_14` do Khối 4 (`sv:532`) và các cổng đó nằm ngoài phạm vi sơ đồ. |
| `lg_sw_grey` + `lg_lb_grey` | mục chú giải "Xám" | **đã bỏ** | Sau khi sửa `OUT_evt`, sơ đồ không còn hộp xám nào; giữ mục chú giải xám sẽ là chú giải rỗng. |
| `lg_sw_ext` + `lg_lb_ext` (mới) | — | `#fff2cc`/`#d6b656` | **R2** — chú giải cho hộp `IN_clk` mới thêm. |
| `IN_clk` (mới) | — | `#fff2cc`/`#d6b656` | **R2** — `clock` (`sv:65`), `reset` (`sv:66`) là cổng vào ngoài module. |
| `NOTE1` (mới) | — | `#f5f5f5`/`#999999` | **R9** — hộp ghi chú phụ. |
| `E0` (edge mới) | — | stroke `#d6b656` | **R7** — khối nguồn là hộp cổng vào ngoài module. |

Rà toàn bộ: 5 hộp còn lại đúng R1/R4/R5/R6 (`IN_dec` `#b1ddf0`, `IN_fsm` `#ffe6cc`, `IN_pay`
`#dae8fc`, `OUT_fsm` `#ffe6cc`, `OUT_dma` `#e1d5e7`; `D1`/`P1`/`P_hold`/`hdr_proc` `#cdeb8b`).
10/10 edge đúng R7. `E3` `fontColor=#2d7600`, `E4` `fontColor=#a50e0e` đúng R8. **Không có cổng
ra nào tô vàng.**

### B. Xử lý finding vòng 2

| # | Kết luận | Xử lý |
|---|---|---|
| N1 | **XÁC NHẬN ĐÚNG** | Đã sửa màu `OUT_evt`, viết lại ghi chú trong hộp, bỏ mục chú giải xám (xem bảng A). |
| N2 | **XÁC NHẬN ĐÚNG** | Đã bố trí lại toàn sơ đồ: `P1` (980,125,520×510) kết thúc `y=635`; khối chú giải dời xuống `y=738`. Khoảng cách `P1` ↔ `lg_title` = 103 px. |
| N3 | **XÁC NHẬN ĐÚNG** | Khe giữa `P1` (mép phải `x=1500`) và cột OUTPUT (mép trái `x=1700`) nay là **200 px**; đồng thời rút gọn nhãn ba edge còn `"6 thanh ghi pooling"` (106 px), `"12 thanh ghi cấu hình"` (118 px), `"\|pool_stride (sv:531)"` (118 px). Chi tiết độ rộng bit và dòng RTL giữ nguyên trong `OUT_fsm`/`OUT_dma`/`OUT_evt`. |
| N4 | **XÁC NHẬN ĐÚNG** | Kiểm lại RTL: `sv:194` `reg [11:0] row_counter`, `sv:195` `reg [7:0] block_counter` (thuộc Khối 3); `sv:280-281` reset hai bộ đếm đó; `sv:317-320` cập nhật chúng dưới điều kiện `_last_row_T_30 & ~(\|pool_stride)` — không phải đường latch cấu hình. Sơ đồ nay dùng dải rời rạc `sv:191-193, 196-204` / `sv:277-279, 282-290` / `sv:309-316, 321-331` ở `subtitle`, `P1` và `IN_clk`; thêm hộp ghi chú `NOTE1` giải thích vì sao dải bị cắt. |
| N5 | **XÁC NHẬN ĐÚNG** | `hdr_proc` nay (600,86,900×26), phủ đúng cột xử lý `x∈[600,1500]`. |
| N6 | **XÁC NHẬN ĐÚNG (kèm đính chính neo dòng)** | Đã thêm `IN_clk`. **Bác bỏ phần neo dòng của N6**: báo cáo đề xuất ghi `clock, reset (sv:274-275)`, nhưng `sv:274-275` là `always @(posedge clock)` và `if (reset)`, không phải nơi khai báo cổng. Khai báo cổng thực tế là `input clock` `sv:65` và `input reset` `sv:66`. Sơ đồ dùng `sv:65`/`sv:66`. |
| N7 | **XÁC NHẬN ĐÚNG** | Sáu ô màu chú giải đã có `fontFamily=Helvetica`; ô mới `lg_sw_ext` cũng vậy. |

Ngoài ra, tự phát hiện và sửa thêm: `subtitle` trước ghi "toàn bộ thanh ghi được đặt về 0 khi
reset — sv:277-290" — thiếu chính xác vì `sv:275-294` reset **20** thanh ghi, trong đó chỉ 12
thanh ghi thuộc Khối 2. Nay ghi "12 thanh ghi cấu hình được đặt về 0 khi reset — sv:277-279,
282-290".

### C. Dọn hình học (G1-G5)

Sơ đồ được bố trí lại hoàn toàn trên khung `2160×1020` (trước `1700×900`), bốn cột tách bạch:
INPUT `x∈[50,330]` — khe nhãn `330→600` (270 px) — XỬ LÝ `x∈[600,1500]` — khe nhãn `1500→1700`
(200 px) — OUTPUT `x∈[1700,2100]`.

- **G1:** bố cục cũ đã sạch (0 va chạm) và bố cục mới giữ nguyên mức đó. `E2b` đi qua hành
  lang trống `y=470` (dưới `P_hold` đáy 456, trên `NOTE1` đỉnh 495) rồi lên theo `x=960`
  (giữa `NOTE1` mép phải 880 và `P1` mép trái 980). `E0` đi theo `y=120`, dưới hàng tiêu đề cột
  (đáy 112) và trên `P1` (đỉnh 125). Kết quả kiểm: **0 va chạm**.
- **G2:** hình thoi `D1` chỉ dùng ba trong bốn điểm giữa cạnh — vào `(0,0.5)` (gộp `E1a`,
  `E1b`, `E2`), ra `(1,0.5)` (`E3`), ra `(0.5,1)` (`E4`). Ba tín hiệu vào được gom về một điểm
  neo đúng theo hướng dẫn G2 (không dùng neo lơ lửng).
- **G3:** khử **14 hộp thiếu chiều cao** theo ước lượng px/dòng — `subtitle` 24→28,
  `hdr_in`/`hdr_out` 20→24, `hdr_proc` 20→26, `IN_dec`/`IN_fsm` 60→64, `NOTE1` 130→145,
  `lg_title` 20→24 và sáu nhãn chú giải 22→26. Chồng lấn thật `P1` × `lg_lb_dec` (366×1 px)
  của vòng 2 được khử ở mục G4.
- **G4:** so vét cạn C(30,2)=435 cặp vertex → **0 cặp chồng lấn**.
- **G5:** mọi nhãn edge đều `labelBackgroundColor=#FFFFFF`; `E0`/`E1a`/`E1b`/`E2`/`E2b` neo
  lệch về phía nguồn (`mxGeometry x=-0.2 … -0.6`) để rơi vào khe trống 270 px. Kiểm dấu chân
  nhãn so với toàn bộ vertex → **0 nhãn phủ lên hộp**.

### D. Kết quả bốn lệnh kiểm tra bắt buộc

```
1) cells: 42  dup: []  missing: []  no-helvetica: []
2) grep -c scala sodokhoi_2_config_cache.drawio  →  0
3) G4 (chồng lấn hộp)      →  0 cặp
4) G1 (đường cắt xuyên hộp) →  0 va chạm
   (bổ sung) G3 tràn chữ    →  0 hộp ;  G5 nhãn phủ hộp →  0 nhãn
```

### E. Còn tồn

- Không còn Critical/Major/Minor/Nit nào thuộc vòng 1 và vòng 2.
- Vấn đề **ngoài phạm vi file này**: `sodokhoi_4_dma_request_gen.drawio` đang tô xám hộp
  `OUT_evt` cho `io_counter_event_signal_14` (`sv:532`) trong khi cổng này chỉ do Khối 4 lái —
  theo R3 phải tô `#e1d5e7`/`#9673a6`. Cần sửa khi hoàn thiện sơ đồ 4.
- Sơ đồ hiện không có hộp `clock`/`reset` ở `sodokhoi_3_control_fsm.drawio`; nếu đồng bộ toàn
  loạt thì bổ sung tương tự `IN_clk` của file này (`sv:65-66`).

### F. Kiểm định độc lập và chỉnh sửa cuối

Toàn bộ trích dẫn RTL trong sơ đồ được đọc lại trực tiếp từ `StoreController.sv` (không dựa
vào báo cáo vòng 2). Kết quả đối chiếu từng dòng:

| Nhóm trích dẫn | Kết quả |
|---|---|
| Cổng `clock` `sv:65`, `reset` `sv:66`; khai báo `io_counter_event_signal_11..14` `sv:177-180` | ĐÚNG |
| 14 thanh ghi `sv:190-204` (`control_state` `sv:190`, `row_counter` `sv:194`, `block_counter` `sv:195` KHÔNG thuộc Khối 2) | ĐÚNG |
| Reset: `stride/activation/acc_scale` `sv:277-279`; `pool_*` `sv:282-290`; `row/block_counter` `sv:280-281` | ĐÚNG — dải rời rạc trong sơ đồ chính xác |
| Bốn nhóm latch `sv:309-313`, `sv:315-316`, `sv:321-324`, `sv:326-330`; chèn giữa là `sv:317-320` (`row_counter`/`block_counter`, điều kiện `_last_row_T_30 & ~(\|pool_stride)`) | ĐÚNG |
| Đích Khối 3: `sv:300`, `sv:308`, `sv:209`, `sv:236`, `sv:266`, `sv:272-273`, `sv:335`, `sv:337` | ĐÚNG |
| Đích Khối 4: `sv:506`, `sv:514`, `sv:520`, `sv:522`, `sv:523`, `sv:526`, `sv:527`, `sv:213`, `sv:217`, `sv:224` | ĐÚNG |
| `assign io_counter_event_signal_13 = \|pool_stride;` `sv:531` — nguồn lái duy nhất là Khối 2 | ĐÚNG (căn cứ áp R3) |
| Wire vào: `_cmd_q_io_deq_valid` `sv:185`, `rs1` `sv:187`, `rs2` `sv:188`, `DoConfig` `sv:225` | ĐÚNG |

**Bốn chỉnh sửa phát sinh trong lần chạy này** (ngoài danh mục N1-N7):

| Phần tử | Sửa | Lý do |
|---|---|---|
| `subtitle` | Bổ sung `_cmd_q_io_deq_valid=1` vào biểu thức điều kiện, đưa `(sv:309)` về đúng vị trí | Điều kiện thực tại `sv:309` là `~(\|control_state) & _cmd_q_io_deq_valid & DoConfig` — bản cũ bỏ sót toán hạng `_cmd_q_io_deq_valid`, không khớp hộp `D1`. Rút gọn kèm theo giữ độ dài 281 ký tự để vẫn vừa một dòng trong chiều cao 28 px. |
| `P_hold` | `sv:309-331` → `sv:309-316, 321-331` | Nhất quán với cách xử lý N4: dải liền mạch chứa `sv:317-320` là đường cập nhật bộ đếm của Khối 3, không phải đường latch cấu hình. Lần sửa 3 đã cắt dải ở `subtitle`/`P1`/`IN_clk` nhưng bỏ sót `P_hold`. |
| `hdr_in`, `hdr_proc`, `hdr_out`, `lg_title` | Chiều cao 24/26 → 28; `lg_title` `y` 738 → 730 | G3 — với `fontSize=12` (≈16,5 px/dòng cộng lề) chiều cao 24/26 px chạm ngưỡng. `hdr_proc` là hộp CÓ nền và viền nên tràn chữ sẽ nhìn thấy được. Hạ `lg_title` lên 730 để giữ khe 8 px với `lg_lb_dec` (`y=766`). |
| Nhãn `E0`, `E2b` | `mxGeometry x` −0,2 → −0,3 và −0,6 → −0,7 | G5 — dịch nhãn về phía nguồn để tăng khoảng hở tới `hdr_proc` (mép trái `x=600`) và `P_hold` (mép trái `x=600`): dấu chân nhãn `E2b` từ mép phải 592 px lùi về 553 px. |

**Xác nhận quy ước màu bản chốt sau khi rà toàn bộ 30 vertex và 10 edge:**

- **R2** — chỉ `IN_clk` (và ô chú giải `lg_sw_ext`) tô `#fff2cc`/`#d6b656`; đúng vì `clock`
  (`sv:65`) và `reset` (`sv:66`) là cổng vào ngoài module.
- **R3** — `OUT_evt` `#cdeb8b`/`#36393d`. **Không còn bất kỳ hộp nào tô `#bac8d3`**, và
  **không có cổng ra nào tô vàng** (kiểm bằng script: `yellow fills = [IN_clk, lg_sw_ext]`).
- **R1/R4/R5/R6/R9** — `IN_dec` `#b1ddf0`, `IN_fsm` `#ffe6cc`, `IN_pay` `#dae8fc`,
  `OUT_fsm` `#ffe6cc`, `OUT_dma` `#e1d5e7`, `D1`/`P1`/`P_hold`/`hdr_proc` `#cdeb8b`,
  `NOTE1` `#f5f5f5`/`#999999` — đạt.
- **R7** — 10/10 edge khớp `strokeColor` khối nguồn (script `R7 edge-stroke mismatch: []`).
- **R8** — `E3` `#2d7600`, `E4` `#a50e0e` — đạt.
- **G2** — hình thoi `D1` dùng đúng bốn điểm giữa cạnh: vào `(0, 0.5)` cho `E1a`/`E1b`/`E2`,
  ra `(1, 0.5)` cho `E3`, ra `(0.5, 1)` cho `E4`. Không có neo lơ lửng.

**Bác bỏ:** không có finding nào của vòng 2 bị bác bỏ về nội dung trong lần chạy này. Riêng
phần neo dòng của N6 đã bị bác bỏ ở lần sửa 3 (đề xuất `sv:274-275` là thân `always`/`if
(reset)`, không phải khai báo cổng) — kết luận đó được xác nhận lại: `sv:65`/`sv:66` mới là
dòng khai báo `input clock` / `input reset`.

**Kết quả bốn lệnh kiểm tra bắt buộc (chạy lại sau chỉnh sửa cuối):**

```
1) cells: 42  dup: []  missing: []  no-helvetica: []
2) grep -c scala sodokhoi_2_config_cache.drawio  →  0
3) G4 chồng lấn hộp        →  0 cặp  (C(30,2) = 435 cặp đã so)
4) G1 đường cắt xuyên hộp  →  0 va chạm  (10 edge × 30 hộp)
   bổ sung: G2 neo hình thoi → 0 vi phạm ; G3 tràn chữ → 0 hộp
            G5 nhãn phủ hộp  → 0 nhãn   ; R7 màu edge → 0 lệch
```

**Còn tồn:** không còn finding nào trong phạm vi file này. Hai việc ngoài phạm vi vẫn giữ
nguyên như mục E: `sodokhoi_4_dma_request_gen.drawio` cần đổi `OUT_evt` sang
`#e1d5e7`/`#9673a6` theo R3 (`io_counter_event_signal_14`, `sv:532`, chỉ Khối 4 lái), và
`sodokhoi_3_control_fsm.drawio` nên bổ sung hộp `clock`/`reset` (`sv:65-66`) để đồng bộ loạt.
