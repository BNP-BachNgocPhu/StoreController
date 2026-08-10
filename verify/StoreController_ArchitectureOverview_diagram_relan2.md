# Tái kiểm lần 2: StoreController_ArchitectureOverview.drawio

**Ngày kiểm:** 2026-08-04
**RTL đối chiếu:**
- `StoreController.sv` — 534 dòng, đọc toàn bộ vùng có nghĩa (cổng L64–181; wire/biểu thức L183–273; always L274–351; instance `cmd_q` L390–499; instance `cmd_tracker` L500–512; assign cổng ra L513–532).
- `DMACommandTracker_1.sv` — 136 dòng, đọc toàn bộ (cổng L64–76; `cmds_0_*` L78–81; cập nhật L99–110; assign L131–134).
- `Queue2_GemminiCmd.sv` — 278 dòng, trọng tâm L165–225 (`empty` L175, `full` L176, `ram_ext` L214, `io_enq_ready = ~full` L224, `io_deq_valid = ~empty` L225).
- `ram_2x274.sv` — 35 dòng, đọc toàn bộ (`reg [273:0] Memory[0:1]` L14; `R0_data` L33).
- File `.drawio` hiện tại: 364 dòng XML, 1 trang, 68 `mxCell` (36 vertex + 30 edge + 2 gốc).

## Trạng thái các finding lần 1

| # lần 1 | Mức | Đã xử lý đúng? | Ghi chú |
|---|---|---|---|
| 1 | Critical | **ĐÚNG** | Hộp `in_dmareqrdy` vàng `#fff2cc/#d6b656`; edge `e_dmareqrdy_dmagen` (`#d6b656`) → `dmagen`. Neo RTL tự kiểm: `input io_dma_req_ready` L119, `_last_row_T_30 = io_dma_req_ready & io_dma_req_valid_0` L238, `io_counter_event_signal_14 = io_dma_req_valid_0 & ~io_dma_req_ready` L532 — tất cả khớp. Không nối thẳng sang `fsm`, nhưng đường `e_dmagen_fsm` ("beat accepted") đã tải đúng ngữ nghĩa L238 → **chấp nhận** |
| 2 | Critical | **ĐÚNG** | Hộp `in_compready` vàng + `e_compready_tracker`. Kiểm chứng: `input io_completed_ready` L173 → `.io_cmd_completed_ready(io_completed_ready)` L508 → `cmds_0_valid <= ~(reset \| io_cmd_completed_ready & io_cmd_completed_valid_0) & …` (`DMACommandTracker_1.sv:103`) |
| 3 | Critical | **ĐÚNG** (cách khác, hợp lệ) | Hai edge `e_tracker_fsm` (L305) và `e_tracker_dmagen` (L229), cả hai `#82b366`. Kiểm chứng: `io_alloc_ready = ~cmds_0_valid` (`DMACommandTracker_1.sv:131`); L229 có AND-term `_cmd_tracker_io_alloc_ready`; L305 có `~(cmd_tracker_io_alloc_valid & _cmd_tracker_io_alloc_ready)` |
| 4 | Critical | **ĐÚNG** | `e_inq_tracker` (`#6c8ebf`), nhãn `io_deq_bits_rob_id_bits[5:0] → io_alloc_bits_tag_rob_id[5:0]`; khớp L496 + L505 |
| 5 | Critical | **ĐÚNG** (cách khác, hợp lệ) | `e_inq_cfg` (`#6c8ebf`) mang `cmd_rs1[63:0]/cmd_rs2[63:0]`; `e_dec_cfg` còn lại vai trò trigger. Khớp L310–L330 (12 thanh ghi) |
| 6 | Critical | **ĐÚNG** (còn thiếu trích dẫn — xem N6) | `e_inq_dmagen` (`#6c8ebf`); L514–520 đúng cho vaddr/laddr |
| 7 | Critical | **ĐÚNG** | `e_inq_status` (`#6c8ebf`) `inq → out_dmareq`; đếm thủ công L458–494 = 40 tín hiệu `io_deq_bits_cmd_status_* → io_dma_req_bits_status_*` |
| 8 | Critical | **ĐÚNG** | `e_cfg_fsm` liệt kê đủ 6: pool_stride/size/porows/pocols/orows/ocols kèm độ rộng. Xác minh Khối 3 dùng đúng 6 tín hiệu này (L236, L266, L270–273, L300, L308, L317, L333–349) và **không** dùng `pool_out_dim` → danh sách chuẩn xác |
| 9 | Critical | **ĐÚNG** | Nhãn mới `io_cmd_ready = cmd_q.io_enq_ready = ~full`; trích dẫn `StoreController.sv:393` (`.io_enq_ready(io_cmd_ready)`) và `Queue2_GemminiCmd.sv:224` (`assign io_enq_ready = ~full`) — **cả hai số dòng đều đúng** |
| 10 | Major | **ĐÚNG** | `out_dmareq` = `#bac8d3/#23445d` (2 nguồn: Khối 4 + Khối 6) |
| 11 | Major | **ĐÚNG** | `in_cmd` tách bạch `inst_{funct[6:0],rs1[4:0],rs2[4:0],xd,xs1,xs2,rd[4:0],opcode[6:0]}` (L69–76) với `cmd_rs1/cmd_rs2[63:0]` (L77–78), có `cmd_status_*`, `rob_id_bits[5:0]` (L116), `from_matmul_fsm/from_conv_fsm` (L117–118). Đủ toàn bộ cổng vào nhóm `io_cmd_*` |
| 12 | Major | **ĐÚNG** | `e_cfg_dmagen` liệt kê đủ 12 thanh ghi; đối chiếu Khối 4 thật sự dùng cả 12 (L209, L213, L217, L219, L230, L506, L514, L520, L522–523, L526–527) |
| 13 | Major | **ĐÚNG** | `out_dmareq` liệt kê đủ nhóm cổng ra L120–171: valid, vaddr[39:0], laddr_{is_acc_addr, accumulate, read_full_acc_row, garbage[11:0], garbage_bit, data[12:0]}, dest, acc_act[2:0], acc_scale[35:0], len[15:0], block[7:0], pool_en, store_en, status_* |
| 14 | Minor | **ĐÚNG** | Hộp `cfg`: `control_state==2'h0 & io_deq_valid & DoConfig` (L309), phụ `rs2[63:32]!=32'hFFFFFFFF` (L315), nhóm pool L321/L326 |
| 15 | Minor | **ĐÚNG** | Tách 3 nhóm bộ đếm; khớp L332–349 (`porow/pocol` chạy cả nhánh `mvout_1d_enabled` L340–343) |
| 16 | Minor | **ĐÚNG** | `e_fsm_dmagen` ghi đủ `[11:0]/[7:0]/[7:0]/[7:0]/[1:0]/[1:0]` (L194–195, L205–208) |
| 17 | Minor | **MỘT PHẦN** (đã khai báo) | `e_clk` có nhãn `clock, reset (…)`; target vẫn là `sc_outer`, chưa tách bus 4 nhánh. Chấp nhận được, không phải lỗi RTL |
| 18 | Minor | **ĐÚNG** | Không còn ký hiệu `.fire`; nhãn = `io_dma_req_ready & io_dma_req_valid` (L238) |
| 19 | Minor | **ĐÚNG** | Chú thích in nghiêng trong hộp `fsm` nêu rõ tên trạng thái do tài liệu đặt (L190) |
| 20 | Minor | **ĐÚNG** | Toàn bộ chú giải xuống y≥900, `sc_outer` kết thúc y=866, `pageHeight=1250` → không còn cắt khung |

**Tổng: 19/20 xử lý đúng, 1/20 xử lý một phần (#17, đã khai báo minh bạch). 0 finding bị xử lý sai.**

## Finding MỚI (8)

| # | Mức | Loại | Phần tử | Vấn đề | Cách sửa đúng |
|---|-----|------|---------|--------|----------------|
| N1 | **Critical** | rtl-fact | Thiếu fan-out của `io_deq_valid` (không có edge `inq → fsm`) | `_cmd_q_io_deq_valid` (`Queue2_GemminiCmd.sv:225` `io_deq_valid = ~empty`) là AND-term ở **bốn** nơi: Khối 2 (điều kiện chốt L309, L315, L321, L326), Khối 3 (`cmd_tracker_io_alloc_valid` L237 và nhánh giữ IDLE L305), Khối 4 (`io_dma_req_valid_0` L229), và `io_busy` L528. Sơ đồ **chỉ vẽ** `e_inq_busy` → `out_busy`; **không có edge nào từ `inq` sang `fsm`**, còn `e_inq_cfg`/`e_inq_dmagen` chỉ mang `cmd_rs1/cmd_rs2`. Lỗi cùng hạng với #3/#4 lần 1 nhưng chưa được phát hiện | Thêm edge `inq → fsm` màu `#6c8ebf` nhãn `io_deq_valid (điều kiện alloc_valid — StoreController.sv:237; giữ IDLE — :305)`; đồng thời bổ sung `io_deq_valid` vào nhãn `e_inq_cfg` (điều kiện chốt :309) và `e_inq_dmagen` (điều kiện `io_dma_req_valid` :229) |
| N2 | **Major** | rtl-fact | Thiếu edge `fsm → cfg` mang `control_state[1:0]` | Bốn khối `if` chốt cấu hình đều bắt đầu bằng `~(\|control_state)` (L309, L315, L321, L326). Hộp `cfg` có **ghi** điều kiện `control_state==2'h0` nhưng **không có mũi tên nào** từ Khối 3 sang Khối 2 → thanh ghi cấu hình thiếu một nguồn điều khiển trên hình | Thêm edge `fsm → cfg` màu `#d79b00` (nguồn = Khối 3) nhãn `control_state[1:0] == 2'h0 (điều kiện chốt — StoreController.sv:309/315/321/326)` |
| N3 | **Major** | rtl-fact | `e_dec_dmagen` thiếu `DoConfig` | Nhãn chỉ có `dst_is_spad (funct==7'h17)`. Nhưng `io_dma_req_valid_0` — chính là tín hiệu hộp `dmagen` khai báo sản sinh (L229) — chứa AND-term `& ~DoConfig`. Vậy Khối 1 lái **hai** tín hiệu vào Khối 4, hình chỉ vẽ một | Sửa nhãn thành `dst_is_spad (funct==7'h17 — :514/:521), DoConfig (chặn io_dma_req_valid — :229)`, giữ `strokeColor=#10739e` |
| N4 | Minor | rtl-fact | `e_cmd_inq` — nhãn `io_cmd_bits_* (274 bit)` | 274 là bề rộng **từ RAM** (`ram_2x274.sv:14` `reg [273:0] Memory[0:1]`), gồm 273 bit lấy từ cổng `io_cmd_bits_*` **cộng 1 bit hằng** `.io_enq_bits_rob_id_valid(1'h1)` (L442). Tổng cổng vào thực: 32 (inst) + 128 (cmd_rs1/rs2) + 105 (status) + 6 (rob_id_bits) + 2 (from_*_fsm) = **273 bit** | Sửa nhãn: `io_cmd_bits_* (273 bit) + io_enq_bits_rob_id_valid = 1'h1 → từ RAM 274 bit (StoreController.sv:442, ram_2x274.sv:14)` |
| N5 | Minor | rtl-fact | `e_dmagen_out` — nhãn `io_dma_req_bits_*` bao trùm cả `*_status_*` | Chuỗi `io_dma_req_bits_*` theo nghĩa đen gồm cả 40 tín hiệu `*_status_*`, nhưng nhóm đó do Khối 6 lái thẳng (L458–494, đã có edge `e_inq_status`). Hai nhãn mâu thuẫn nhau, gây ấn tượng bị lái kép | Sửa nhãn `e_dmagen_out` thành `io_dma_req_valid, io_dma_req_bits_* (trừ *_status_*)` |
| N6 | Minor | rtl-fact | `e_inq_dmagen` — trích dẫn dòng chưa phủ hết nội dung nhãn | Nhãn ghi `(vaddr, laddr, len, blocks, bytes_to_read — StoreController.sv:514-520)`, nhưng `blocks`/`len` lấy `cmd_rs2[38:32]` ở L221–222, L235, L524; `bytes_to_read`/`row_counter_max` lấy `cmd_rs2[53:48]` ở L269, L506; `read_full_acc_row` lấy `cmd_rs2[29]` ở L232 — đều nằm ngoài dải trích dẫn | Sửa trích dẫn: `StoreController.sv:221-222, :232, :235, :269, :506, :514-520, :524` |
| N7 | Minor | rtl-fact | `e_fsm_inq` — nhãn `io_deq_ready (dequeue theo control_state)` chưa đủ | L446: `.io_deq_ready((\|control_state) ? ~_GEN_13 & (_GEN_14 ? _GEN_15 : (&control_state) & last_row_1) : _cmd_q_io_deq_valid & DoConfig)`. Ở IDLE, `io_deq_ready = io_deq_valid & DoConfig` (nhả lệnh cấu hình ngay), không chỉ phụ thuộc `control_state` | Sửa nhãn: `io_deq_ready — StoreController.sv:446 (ở IDLE = io_deq_valid & DoConfig; ở các trạng thái quét = điều kiện kết thúc lệnh)` |
| N8 | Minor | ngôn ngữ | `title` + `<diagram name>` bằng tiếng Anh | Nhãn `title` là `StoreController — Architecture Overview` và `<diagram name="StoreController - architecture overview">`, trong khi 6 sơ đồ anh em đều dùng tiếng Việt (`SƠ ĐỒ KHỐI HOẠT ĐỘNG — Khối N: …`). Vi phạm quy ước 9 (toàn bộ chữ tiếng Việt, chỉ tên tín hiệu giữ tiếng Anh) | Đổi thành `SƠ ĐỒ KIẾN TRÚC TỔNG QUAN — StoreController` và `<diagram name="So do kien truc tong quan - StoreController">` |

## Kiểm tra chồng lấn hộp

Đã so sánh `mxGeometry x/y/width/height` của **toàn bộ 36 vertex** (tổ hợp 630 cặp):

| Cặp | Loại | Kết luận |
|---|---|---|
| `sc_outer` × `inq`, `decode`, `cfg`, `fsm`, `dmagen`, `tracker` | **BAO HÀM** (containment) | Hợp lệ — 6 khối nội bộ nằm trọn trong khung module `sc_outer` (340,46,1160×820); đây là ý đồ thiết kế, không phải lỗi |
| Mọi cặp còn lại | — | **KHÔNG có cặp nào chồng lấn một phần** |

Chi tiết đã kiểm:
- Cột cổng vào `in_clkrst`(y70–110) / `in_cmd`(150–320) / `in_dmaresp`(340–380) / `in_compready`(400–450) / `in_dmareqrdy`(480–530), cùng x=100–300: khe hở nhỏ nhất 20 px.
- Cột cổng ra `out_cmdready`(90–140) / `out_dmareq`(180–330) / `out_completed`(350–420) / `out_busy`(440–490) / `out_cnt`(510–570), cùng x=1560–1780: khe hở nhỏ nhất 20 px; toàn bộ nằm ngoài `sc_outer` (x≥1560 > 1500) — đúng quy ước cổng ngoài.
- Chú giải: `lg_*` cột trái x=100–896 y=900–1138; `lg_note` x=960–1500 y=900–1050 → không giao nhau, và toàn bộ nằm dưới `sc_outer` (kết thúc y=866). `title` (y=8–38) không chạm `sc_outer` (bắt đầu y=46).
- **Đường nối:** dựng lại 30 đường từ `exitX/exitY` + `Array points` + `entryX/entryY`; **không đoạn nào cắt qua hộp không phải nguồn/đích**. Hành lang mới dùng cho các đường bổ sung (x=308/318/330/368, y=660/700) đều trống.

## Kiểm tra bắt buộc & 5 nhóm rà soát

- **(D) Toàn vẹn XML:** `cells: 68  dup: []  missing: []` — đạt. Cả 30 edge có `source=`/`target=` trỏ id có thật.
- **(E) Vi phạm `.scala`:** `grep -c scala` → **0** — đạt.
- **(B) Màu khối:** 6 khối nội bộ khớp tuyệt đối bảng quy ước; 5 hộp cổng vào vàng `#fff2cc/#d6b656`; `out_cmdready` xanh dương (nguồn duy nhất Khối 6, L393), `out_completed` xanh lá (nguồn duy nhất Khối 5, L509–510), `out_dmareq`/`out_busy`/`out_cnt` xám `#bac8d3/#23445d` (≥2 khối lái: L458–494+L513–527, L528, L529–532) — **0 lỗi**.
- **(C) Màu bus:** 30/30 edge có `strokeColor` **bằng đúng** `strokeColor` khối nguồn — **0 lỗi color-bus**. Không có hình thoi nên quy tắc màu nhánh Đúng/Sai không áp dụng.
- **(D) Nhãn:** 0 cell có `value` mà thiếu `fontFamily=Helvetica`.
- **(A) Đúng/sai kỹ thuật:** các biểu thức trên hình đều khớp netlist — `dst_is_spad` (L220), `DoConfig` (L225), `alloc_valid` (L237), `io_busy` (L528), `signal_11` (L227/L529), `signal_12` (L228/L530), `signal_13` (L531), `signal_14` (L532), `io_alloc_ready = ~cmds_0_valid` (Tracker L131), `io_cmd_completed_valid = cmds_0_valid & bytes_left==14'h0` (Tracker L81), `bytes_left -= 14'h1` (Tracker L107), 12 thanh ghi cấu hình (L191–204), 6 bộ đếm quét (L194–195, L205–208), hàng đợi sâu 2 × 274 bit. Sai sót còn lại là **N1–N7** ở trên.

## Kết luận

**Còn 1 Critical + 2 Major + 5 Minor.**

Toàn bộ 20 finding lần 1 đã được xử lý đúng (19 trọn vẹn, 1 một phần đã khai báo — #17), 0 finding bị bác bỏ sai, 0 lỗi hồi quy về bố cục/màu/XML (không có cặp hộp chồng lấn một phần, 30/30 edge đúng màu nguồn, `dup: []` / `missing: []` / `grep -c scala = 0`).

8 finding mới đều là **thiếu sót tồn tại từ trước, lần 1 chưa phát hiện**, không phải do lần sửa gây ra. Ưu tiên xử lý N1 (fan-out `io_deq_valid`, đặc biệt là edge `inq → fsm` hiện hoàn toàn vắng mặt) và N2 (`control_state → cfg`) — đây là hai đường điều khiển có thật trong netlist mà sơ đồ chưa vẽ; sau đó tới N3 rồi các mục nhãn N4–N8.
