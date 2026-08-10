# Kiểm tra sơ đồ: sodokhoi_3_control_fsm.drawio

**Ngày kiểm:** 2026-08-04
**RTL đối chiếu:** `/data/phubn/chipyard/document/StoreController/StoreController.sv` — đã đọc toàn bộ 534 dòng, tập trung: sv:119 (io_dma_req_ready), sv:177-180 (counter-event ports), sv:183-190 (wire cmd_tracker/cmd_q, reg control_state), sv:194-208 (6 bộ đếm), sv:209 (mvout_1d_enabled), sv:221-238 (blocks, DoConfig, mvout_1d_rows, counter events, io_dma_req_valid, _GEN_10, _last_row_T_26, alloc_valid, _last_row_T_30), sv:263-273 (_GEN_13/14/15, last_row_1, các hằng biên), sv:274-351 (khối always @(posedge clock): reset sv:275-295, chuyển trạng thái sv:297-308, ghi cấu hình sv:309-331, cập nhật bộ đếm sv:317-319 và sv:332-349), sv:446 (io_deq_ready), sv:500-512 (instance cmd_tracker), sv:513-532 (các assign đầu ra).
**Tham chiếu chéo:** `sodokhoi_2_config_cache.drawio` (hộp `IN_fsm`), `sodokhoi_4_dma_request_gen.drawio` (hộp `OUT_evt`), `sodokhoi_6_input_queue.drawio` (hộp `OUT_busy`).

## Tên ↔ nội dung

Tiêu đề "Khối 3: Control FSM (Máy trạng thái điều khiển trung tâm)" phản ánh đúng nội dung: sơ đồ mô tả thanh ghi `control_state[1:0]` (sv:190), bảng chuyển trạng thái (sv:297-308), điều kiện kết thúc quét `_GEN_15`/`last_row_1` (sv:265-266) và 6 bộ đếm quét (sv:194-195, 205-208). Phạm vi vẽ khớp phạm vi tên gọi, không lấn sang chức năng khối khác.

## Findings (9)

| # | Mức | Loại | Phần tử | Vấn đề | Cách sửa đúng | Xử lý |
|---|-----|------|---------|--------|----------------|-------|
| 1 | Critical | rtl-fact | (thiếu hộp OUT) — không có hộp/cạnh nào tới Config cache | Sơ đồ bỏ sót một fan-out quan trọng của `control_state`: điều kiện `~(\|control_state)` (tức state==2'b00) là tín hiệu CHO PHÉP GHI của toàn bộ 12 thanh ghi cấu hình — sv:309 (stride, activation, pool_stride, pool_size), sv:315 (acc_scale), sv:321 (pool_out_dim, pool_orows, pool_ocols), sv:326 (pool_porows, pool_pocols, pool_upad, pool_lpad). Sơ đồ Khối 2 (`sodokhoi_2_config_cache.drawio`, hộp `IN_fsm` + cạnh `E1b` nhãn "control_state==00") ĐÃ vẽ chiều nhận này, nên hai tài liệu bất đối xứng. Trong hình chỉ có câu chữ ở `S_TAB` ("nhả lệnh cho Config cache") chứ không có đường tín hiệu. | Thêm hộp OUTPUT `OUT_cfg` ở cột OUTPUT, tô màu Khối 2 `fillColor=#cdeb8b;strokeColor=#36393d`, nội dung: "Config cache — `control_state==2'b00` là điều kiện cho phép ghi 12 thanh ghi cấu hình (sv:309, 315, 321, 326)". Nối cạnh `P_TAB → OUT_cfg`, `strokeColor=#d79b00` (màu khối nguồn = Khối 3), nhãn `control_state[1:0]`. | **ĐÃ SỬA** — thêm hộp `OUT_cfg` (x=1160,y=730,500x150, #cdeb8b/#36393d) + cạnh `E_tab_cfg` (P_TAB→OUT_cfg, stroke #d79b00); cập nhật legend `lg_lb_cfg` |
| 2 | Critical | rtl-fact | `IN_q`, dòng "io_deq_bits_cmd_rs2[53:48] — số hàng trừ 1 (sv:269)" | Mô tả sai ngữ nghĩa trường bit: `rs2[53:48]` chứa SỐ HÀNG (`rows`), còn giá trị "số hàng trừ 1" là wire `_row_counter_max_T_1 = _cmd_q_io_deq_bits_cmd_rs2[53:48] - 6'h1` tại sv:269. Nhãn hiện tại còn tự mâu thuẫn với `P_END` ("row_counter == rs2[53:48]-1") và `P_CNT` ("biên rs2[53:48]-1"): nếu trường đã là rows-1 thì biên sẽ thành rows-2. | Sửa thành: "io_deq_bits_cmd_rs2[53:48] — số hàng (rows) của lệnh mvout; giá trị biên đếm = rs2[53:48]-1, wire `_row_counter_max_T_1` (sv:269)". | **ĐÃ SỬA** — nhãn `IN_q` đổi thành "số hàng (rows)…; biên đếm = rs2[53:48]-1, wire `_row_counter_max_T_1[5:0]` (sv:269)"; nới chiều cao hộp 100→130 và dịch IN_trk/IN_cfg/IN_dma/IN_port xuống 30 px |
| 3 | Major | color-block | `OUT_cnt` (fillColor=#bac8d3, strokeColor=#23445d) và legend `lg_lb_grey` | Hộp chỉ chứa `io_counter_event_signal_11` và `io_counter_event_signal_12`; cả hai đều CHỈ do `control_state` (Khối 3) lái — sv:227/529 và sv:228+530 (`_io_dma_req_valid_T_6 \| (&control_state)`). Theo quy tắc "cổng ra ngoài do 1 khối lái thì tô màu khối đó, ≥2 khối mới tô xám", màu xám là sai. Lý do ghi trong hộp ("cả nhóm signal_11..14 có nhiều khối nội bộ cùng đóng góp") không hợp lệ vì signal_13 (sv:531, Config cache) và signal_14 (sv:532, DMA Request Generation) là CÁC CỔNG RIÊNG, không nằm trong hộp này và không hợp nhất bus với signal_11/12. | Đổi `OUT_cnt` sang `fillColor=#ffe6cc;strokeColor=#d79b00`; xoá câu giải thích "tô xám vì..."; sửa legend `lg_lb_grey` (đang gán nhầm signal_11/12 cho màu xám) — hoặc bỏ hẳn swatch xám khỏi chú giải của trang này. Ghi chú thống nhất: `sodokhoi_4_dma_request_gen.drawio` hộp `OUT_evt` (signal_14, cũng chỉ 1 khối lái) đang mắc đúng lỗi này, cần sửa đồng bộ; riêng `OUT_busy` trong `sodokhoi_6` tô xám là ĐÚNG (sv:528 có 2 nguồn). | **ĐÃ SỬA** — `OUT_cnt` đổi sang #ffe6cc/#d79b00, thay chú thích "tô xám" bằng giải thích signal_13/14 là cổng riêng; bỏ swatch `lg_sw_grey`/`lg_lb_grey`, thay bằng ghi chú `lg_lb_nogrey`; cập nhật `lg_lb_fsm` |
| 4 | Minor | rtl-fact | `S_TAB`, dòng "2'b10 — SWEEP_LINEAR: quét tuyến tính/1D bằng row_counter, block_counter" | Liệt kê thiếu: ở chế độ `mvout_1d_enabled` (state cũng là 2'b10), `pocol_counter` và `porow_counter` vẫn được cập nhật (sv:340-343). Mâu thuẫn nhẹ với `P_CNT` — nơi đã mô tả đúng cả 4 bộ đếm ở nhánh tuyến tính/1D. | Bổ sung: "…bằng row_counter, block_counter; riêng chế độ 1D (mvout_1d_enabled) còn tăng thêm pocol_counter/porow_counter (sv:340-343)". | **ĐÃ SỬA** — bổ sung "riêng chế độ 1D (mvout_1d_enabled) còn tăng thêm pocol_counter[7:0]/porow_counter[7:0] (sv:340-343)" |
| 5 | Minor | rtl-fact | `P_TAB`, chú thích "(khối always @(posedge clock), sv:296-308)" | Trích dẫn dòng chưa chính xác: khối `always @(posedge clock)` bắt đầu ở sv:274; sv:296 chỉ là `else begin` của nhánh không-reset; phần chuyển trạng thái thực sự nằm ở sv:297-308. | Sửa thành "(khối always @(posedge clock) sv:274; đoạn chuyển trạng thái sv:297-308)". | **ĐÃ SỬA** — đổi thành "(khối always @(posedge clock) sv:274; đoạn chuyển trạng thái sv:297-308)" |
| 6 | Minor | xml | Nhãn của `IN_q`, `IN_dec`, cạnh `E_q_D1`, `E_q_END`; đối chiếu `E_trk_D1` | Quy ước đặt tên không nhất quán: một số nơi dùng tên wire netlist đầy đủ (`_cmd_tracker_io_alloc_ready`, `_GEN_15`, `_last_row_T_26`), nơi khác dùng tên rút gọn không tồn tại trong netlist StoreController (`io_deq_valid` — netlist là `_cmd_q_io_deq_valid`, sv:185; `rs2[53:48]`, `rs2[38:32]` — netlist là `_cmd_q_io_deq_bits_cmd_rs2[...]`, sv:188; `funct`, `rs1[1:0]` ở `IN_dec` — netlist là `_cmd_q_io_deq_bits_cmd_inst_funct`, `_cmd_q_io_deq_bits_cmd_rs1[1:0]`, sv:186-187). | Hoặc dùng tên wire đầy đủ ở mọi nhãn, hoặc thêm một dòng quy ước vào `subtitle`: "tên rút gọn io_deq_* ≡ _cmd_q_io_deq_* trong netlist". | **ĐÃ SỬA** — thêm dòng quy ước vào `subtitle`: tên rút gọn io_deq_* ≡ wire netlist _cmd_q_io_deq_* (sv:185-189) |
| 7 | Minor | xml | Cạnh `E_cnt_end`, nhãn "row/block/porow/pocol/wrow/wcol_counter" | Thiếu chú thích độ rộng bit cho tín hiệu >1 bit, trong khi cạnh `E_cnt_dma` cùng nguồn `P_CNT` lại ghi đủ. | Ghi rõ: `row_counter[11:0], block_counter[7:0], porow_counter[7:0], pocol_counter[7:0], wrow_counter[1:0], wcol_counter[1:0]`. | **ĐÃ SỬA** — nhãn `E_cnt_end` ghi đủ độ rộng bit 6 bộ đếm |
| 8 | Minor | rtl-fact | `OUT_dma`, dòng "control_state[1:0] → điều kiện io_dma_req_valid (sv:229, 513)" | Chưa đầy đủ: sv:229 tạo `io_dma_req_valid` từ `control_state` VÀ các bộ đếm — `(state==2'b10) & (\|{block_counter, row_counter})`, `(&control_state) & (\|{wcol_counter, wrow_counter, pocol_counter, porow_counter})` — ngoài ra còn `_cmd_tracker_io_alloc_ready` ở nhánh state==2'b00. Cạnh `E_cnt_dma` có mang 6 bộ đếm sang nên đường tín hiệu không sai, chỉ chú thích thiếu. | Sửa thành: "control_state[1:0] + 6 bộ đếm (kiểm tra khác 0) → io_dma_req_valid (sv:229, 513)". | **ĐÃ SỬA** — đổi thành "control_state[1:0] + 6 bộ đếm (kiểm tra khác 0) → io_dma_req_valid (sv:229, 513)" |
| 9 | Minor | color-block | `S_TAB` (x=40, y=660) | Hộp "BẢNG TRA — 4 trạng thái" tô đúng màu Khối 3 (#ffe6cc/#d79b00) nhưng đặt trong dải toạ độ của cột INPUT (x=40), dưới `IN_port`, dễ bị hiểu nhầm là một nguồn tín hiệu vào. Đây là lỗi bố cục/thẩm mỹ, không sai kỹ thuật. | Chuyển `S_TAB` xuống dưới cột KHỐI XỬ LÝ (x≈350-650) hoặc thêm nhãn "BẢNG TRA — không phải đường tín hiệu" để tách khỏi cột INPUT. | **ĐÃ SỬA** — dời `S_TAB` từ (40,660,290x220) sang (350,620,260x290) thuộc cột KHỐI XỬ LÝ, kèm ghi chú "bảng tra thuộc KHỐI XỬ LÝ, không phải đường tín hiệu vào" |

## Những mục đã kiểm và ĐẠT (không tính là finding)

- **Bảng chuyển trạng thái `P_TAB`**: cả 4 nhánh khớp sv:297-308, kể cả đường tắt IDLE→2'b10/2'b11 khi `fire==1` (sv:307-308) và mã `{1'h1, |pool_stride}` (sv:300, 308). Reset đồng bộ sv:276 đúng.
- **`P_END`**: biểu thức `_GEN_15` (sv:265) và `last_row_1` (sv:266) chép đúng từng vế, kể cả vế `block_counter==8'h0 & row_counter==12'h0` và `_last_row_T_26 = pool_size-1` (sv:236).
- **`P_CNT`**: toàn bộ 6 bộ đếm — điều kiện tăng, giá trị biên và số dòng sv:317-319, 334-337, 340-343, 346-349 — khớp RTL; ghi chú "điều kiện cập nhật KHÔNG chứa control_state" là chính xác và có giá trị.
- **`P_FIRE`**: `io_dma_req.fire = io_dma_req_ready & io_dma_req_valid`, wire netlist `_last_row_T_30` (sv:238) — đúng.
- **`OUT_q`**: 4 nhánh của `io_deq_ready` (sv:446) đúng hoàn toàn. **`OUT_trk`**: `cmd_tracker_io_alloc_valid = ~(|control_state) & io_deq_valid & ~DoConfig` (sv:237) đúng. **`D1`**: dạng phủ định sv:305 đúng.
- **Độ rộng bit** của `control_state[1:0]`, `row_counter[11:0]`, `block_counter[7:0]`, `porow/pocol_counter[7:0]`, `wrow/wcol_counter[1:0]`, `pool_*` — khớp sv:190, 194-208.
- **Màu bus (nhóm C)**: kiểm tra đủ 22/22 edge, `strokeColor` của mọi cạnh đều bằng `strokeColor` của khối NGUỒN (#10739e, #6c8ebf, #82b366, #36393d, #9673a6, #d6b656, #d79b00). **Không có edge sai màu.**
- **Toàn vẹn XML (nhóm D)**: 63 mxCell, không trùng id, 22/22 edge có `source=`/`target=` trỏ tới id có thật, id đặt có nghĩa (`IN_*`, `P_*`, `OUT_*`, `E_*`, `lg_*`), 100% cell có chữ đều dùng `fontFamily=Helvetica`.
- **Quy ước trích dẫn (nhóm E)**: quét toàn file — **0 lần** xuất hiện chuỗi `.scala` (không có "StoreController.scala", "DMACommandTracker.scala", "Decoupled.scala"). Mọi trích dẫn đều ở dạng `sv:<dòng>`. ĐẠT.
- **Không phát hiện tín hiệu/nhánh bịa đặt**: bốn tên IDLE / WAIT_FIRST_BEAT / SWEEP_LINEAR / SWEEP_POOL được khai báo rõ trong `subtitle` và `S_TAB` là quy ước tài liệu, không phải định danh netlist — cách xử lý này đúng chuẩn.

## Kết luận

Sơ đồ có chất lượng kỹ thuật cao: bảng chuyển trạng thái, điều kiện kết thúc quét và logic 6 bộ đếm đều chép đúng RTL đến từng biểu thức và độ rộng bit; màu bus và toàn vẹn XML đạt tuyệt đối; không vi phạm quy ước cấm trích dẫn `.scala`.

Tổng cộng **9 finding**: **2 Critical** (thiếu đường ra Control FSM → Config cache; mô tả sai ngữ nghĩa trường `rs2[53:48]`), **1 Major** (hộp `OUT_cnt` tô xám sai quy tắc cho cổng ra chỉ do 1 khối lái, kéo theo legend sai), **6 Minor** (mô tả thiếu ở `S_TAB`/`OUT_dma`, trích dẫn dòng của `P_TAB`, tên tín hiệu rút gọn không nhất quán, thiếu độ rộng bit trên cạnh `E_cnt_end`, bố cục `S_TAB`).

Không sửa file `.drawio` trong bước audit này; các mục Critical/Major cần được xử lý trước khi chốt bản vẽ, và finding #3 cần rà đồng bộ sang `sodokhoi_4_dma_request_gen.drawio`.

## Lần sửa 1 — 2026-08-04

Đã đọc lại RTL `StoreController.sv` để tự kiểm chứng từng finding Critical/Major trước khi sửa:

- **Finding 1 — XÁC NHẬN.** sv:309/315/321/326 đều mang tiền tố điều kiện `~(|control_state) & _cmd_q_io_deq_valid & DoConfig`, chi phối đúng 12 thanh ghi cấu hình (4 + 1 + 3 + 4). Sơ đồ trước đó không có hộp/cạnh nào biểu diễn fan-out này.
- **Finding 2 — XÁC NHẬN.** sv:269 `_row_counter_max_T_1 = _cmd_q_io_deq_bits_cmd_rs2[53:48] - 6'h1` chứng minh trường `rs2[53:48]` là `rows`, phép trừ 1 nằm ngoài trường bit.
- **Finding 3 — XÁC NHẬN.** sv:529 `io_counter_event_signal_11 = io_counter_event_signal_11_0` (sv:227 = `control_state == 2'h1`) và sv:530 `io_counter_event_signal_12 = _io_dma_req_valid_T_6 | (&control_state)` — cả hai biểu thức thuần `control_state`, không có nguồn khối khác. sv:531 (`|pool_stride`) và sv:532 (`io_dma_req_valid_0 & ~io_dma_req_ready`) là các cổng riêng biệt.

**Không có finding nào bị BÁC BỎ.**

**Tổng kết:** 9/9 finding ĐÃ SỬA (2 Critical, 1 Major, 6 Minor) — bao gồm cả 6 Minor vì tất cả đều thuộc nhóm sửa nhãn/độ rộng bit/legend/bố cục rẻ và chắc chắn.

**Thay đổi kèm theo để giữ bố cục sạch:** dịch các hộp cột INPUT (`IN_trk`, `IN_cfg`, `IN_dma`, `IN_port`) xuống 30 px cho khớp `IN_q` cao thêm; hiệu chỉnh waypoint của `E_q_END` (336,294)/(336,484)/(636,484), `E_cfg_END` (626,491), `E_cfg_CNT` (336,517) theo toạ độ mới. Không hộp nào chồng lấn.

**Kết quả kiểm tra sau khi sửa:**

```
cells: 64 dup: [] missing: []
no-helvetica: []
grep -c scala sodokhoi_3_control_fsm.drawio  ->  0
```
