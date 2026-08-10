# Kiểm tra sơ đồ: sodokhoi_5_dma_command_tracker.drawio

**Ngày kiểm:** 2026-08-04
**RTL đối chiếu:**
- `document/StoreController/DMACommandTracker_1.sv` — đọc toàn bộ 136 dòng (cổng sv:64-76; thanh ghi sv:78-80; tổ hợp sv:81-82, 99; assertion sv:83-98 và 101-102; always sequential sv:100-110; khối khởi tạo ngẫu nhiên sv:111-130; assign đầu ra sv:131-134).
- `document/StoreController/StoreController.sv` — nối dây instance `cmd_tracker` sv:500-512; kiểm tra bổ sung các dòng được sơ đồ trích dẫn: sv:172-176 (cổng module), sv:183-184, sv:229, sv:237, sv:305, sv:446, sv:528.
- Đối chiếu chéo quy ước với các sơ đồ cùng bộ: `sodokhoi_3_control_fsm.drawio`, `sodokhoi_4_dma_request_gen.drawio`, `sodokhoi_6_input_queue.drawio` và `PLAN_StoreController_Doc.md`.

## Tên ↔ nội dung

Tiêu đề "Khối 5: DMACommandTracker (Theo dõi lệnh DMA đang bay)" phản ánh đúng nội dung: sơ đồ mô tả trọn vẹn sub-module `DMACommandTracker_1` một slot (cấp phát → đếm ngược lượt phản hồi → phát `cmd_completed` → giải phóng slot) cùng phần nối dây tại instance `cmd_tracker`. Phụ đề khẳng định "đúng 1 slot, 3 thanh ghi, sv:78-80" khớp RTL và khớp §4 của `PLAN_StoreController_Doc.md`; ghi chú "hậu tố `_1` không mang nghĩa số slot" là chính xác và có giá trị chống hiểu lầm.

## Findings (8)

| # | Mức | Loại | Phần tử | Vấn đề | Cách sửa đúng | Xử lý |
|---|-----|------|---------|--------|----------------|-------|
| 1 | Critical | rtl-fact | `OUT_allocready` (hộp "Control FSM (Khối 3) — io_alloc_ready…") | Câu "`_cmd_tracker_io_alloc_ready`: … và **điều kiện dequeue cmd_q (StoreController.sv:305)**" sai sự thật. StoreController.sv:305 là nhánh `else if (~_cmd_q_io_deq_valid \| DoConfig \| ~(cmd_tracker_io_alloc_valid & _cmd_tracker_io_alloc_ready))` nằm trong khối `always` cập nhật `control_state` — đó là điều kiện **giữ nguyên trạng thái IDLE** của FSM, không phải điều kiện dequeue. Điều kiện dequeue thật của `cmd_q` là cổng `.io_deq_ready` tại **StoreController.sv:446** = `(\|control_state) ? ~_GEN_13 & (_GEN_14 ? _GEN_15 : (&control_state) & last_row_1) : _cmd_q_io_deq_valid & DoConfig`, **hoàn toàn không chứa** `_cmd_tracker_io_alloc_ready`. Sơ đồ Khối 3 (`sodokhoi_3_control_fsm.drawio`) diễn giải sv:305 đúng là "giữ IDLE", nên bản Khối 5 còn mâu thuẫn nội bộ với bộ tài liệu. | Sửa nhãn thành: "→ `_cmd_tracker_io_alloc_ready` (sv:183, 504): (a) là 1 trong 4 điều kiện phát `io_dma_req_valid_0` ở nhánh IDLE (StoreController.sv:229); (b) cùng `cmd_tracker_io_alloc_valid` tạo bắt tay cấp phát quyết định FSM rời trạng thái IDLE (StoreController.sv:305-306)". Bỏ hẳn cụm "điều kiện dequeue cmd_q"; nếu muốn nhắc `cmd_q` thì phải ghi rõ dequeue do sv:446 quyết định và không dùng `alloc_ready`. | **ĐÃ SỬA** — xác nhận sv:305 là nhánh `else if` có thân rỗng (sv:306, giữ nguyên `control_state`), sv:446 không chứa `_cmd_tracker_io_alloc_ready`; đã viết lại `OUT_allocready` theo (a)/(b) và ghi rõ dequeue do sv:446 quyết định. |
| 2 | Major | rtl-fact | Cột INPUT (thiếu hộp) + `P1`/`P2`/`P3` | Thiếu hoàn toàn cổng `clock` và `reset` (DMACommandTracker_1.sv:65-66, nối tại StoreController.sv:501-502) mặc dù đây là khối tuần tự: cả 3 thanh ghi cập nhật tại `always @(posedge clock)` (sv:100-110) và `reset` là một số hạng thực sự trong phương trình trạng thái `cmds_0_valid <= ~(reset \| …) & (…)` (sv:103) đang được vẽ trong hộp `P3`. Tín hiệu `reset` xuất hiện trên hình mà không có hộp nguồn/mũi tên. Sơ đồ Khối 6 cùng bộ đã có hộp `IN_clk` + edge `E_clk` cho `clock, reset`, nên bản này lệch quy ước. | Thêm hộp `IN_clk` "Cổng ngoài module — clock, reset (StoreController.sv:501-502)" ở cột INPUT, `fillColor=#fff2cc; strokeColor=#d6b656`, và edge nhãn "clock, reset" với `strokeColor=#d6b656` trỏ vào `P_SLOT` (hoặc `P1`), đúng như cách `IN_clk`/`E_clk` được dựng trong `sodokhoi_6_input_queue.drawio`. | **ĐÃ SỬA** — thêm hộp `IN_clk` (x=60, y=230, 260×54, `#fff2cc`/`#d6b656`) và edge `E_clk` `strokeColor=#d6b656` vào `P_SLOT`; bổ sung `clock, reset` vào dòng chú giải màu vàng. |
| 3 | Minor | rtl-fact | `D1` (hình thoi "Slot rỗng?") | Điều kiện trên hình chỉ ghi `~cmds_0_valid`, trong khi nhánh Đúng (`E6`) lại kết luận "`_GEN_0 = 1` → cấp phát". Theo sv:99, `_GEN_0 = io_alloc_valid & ~cmds_0_valid`; khi `~cmds_0_valid` nhưng `io_alloc_valid = 0` thì nhánh Đúng không được cấp phát. Hình thoi thiếu một vế của điều kiện. | Đổi nhãn `D1` thành "Slot rỗng và có yêu cầu cấp phát? `_GEN_0 = io_alloc_valid & ~cmds_0_valid` (sv:99)", giữ chú thích phụ `io_alloc_ready = ~cmds_0_valid` (sv:131) như hiện tại. | **ĐÃ SỬA** — `D1` đổi thành "Slot rỗng và có yêu cầu cấp phát? `_GEN_0 = io_alloc_valid & ~cmds_0_valid` (sv:99)", nới hình thoi lên 240×130. |
| 4 | Minor | rtl-fact | `P1` (dòng "Khi _GEN_0 = 1: cmds_0_valid <= 1 (sv:103)") | Lược bỏ số hạng `~reset`: sv:103 cho `cmds_0_valid <= ~(reset \| io_cmd_completed_ready & io_cmd_completed_valid_0) & (_GEN_0 \| cmds_0_valid)`, nên khi `_GEN_0 = 1` mà `reset = 1` thì `cmds_0_valid` vẫn về 0. Hộp `P3` có nêu vế reset nhưng `P1` đọc độc lập sẽ sai. | Sửa thành "Khi `_GEN_0 = 1` và `~reset`: `cmds_0_valid <= 1` (sv:103)". | **ĐÃ SỬA** — `P1` tách hai nhóm: nhánh `cmds_0_valid` có `~reset` (sv:103), nhánh nạp `tag_rob_id`/`bytes_left` không chịu reset đồng bộ (sv:104-109). |
| 5 | Minor | rtl-fact | `P2` (hộp "Đếm ngược bộ đếm phản hồi") | Chưa nêu rằng phép trừ **không bị chặn** bởi `cmds_0_valid` hay `bytes_left > 0`: sv:106-107 trừ 1 cho mọi xung `io_request_returned_valid`, nên khi `bytes_left = 14'h0` giá trị wrap về `14'h3FFF` trên phần cứng đã tổng hợp (assertion A2 chỉ tồn tại trong mô phỏng, sv:83-98). Đây là quirk cần ghi rõ trong tài liệu DV. | Bổ sung 1 dòng vào `P2`: "Phép trừ không có điều kiện bảo vệ theo `cmds_0_valid`/`bytes_left`; nếu phản hồi về khi `bytes_left = 0` thì bộ đếm cuộn vòng về `14'h3FFF` — chỉ assertion mô phỏng (sv:91-96) bắt được, phần cứng tổng hợp không chặn." | **ĐÃ SỬA** — thêm đoạn "KHÔNG CÓ ĐIỀU KIỆN BẢO VỆ" vào `P2` (cuộn vòng về `14'h3FFF`, chỉ assertion mô phỏng sv:91-96 phát hiện); nới `P2` lên 300×225. |
| 6 | Minor | rtl-fact | `E13` (nhãn nhánh Sai của `D2`) | Nhánh Sai chỉ ghi "cmds_0_bytes_left ≠ 0 → chờ thêm phản hồi", bỏ sót trường hợp `cmds_0_valid = 0` (slot rỗng) cũng cho `io_cmd_completed_valid_0 = 0` theo sv:81. | Sửa nhãn thành "Sai: `~cmds_0_valid` (slot rỗng) hoặc `cmds_0_bytes_left ≠ 0` → chưa phát completed". | **ĐÃ SỬA** — nhãn `E13` thành "Sai: `~cmds_0_valid` (slot rỗng) hoặc `cmds_0_bytes_left ≠ 0` → chưa phát completed". |
| 7 | Minor | rtl-fact | `E15` (nhãn "io_busy = cmds_0_valid (sv:134)") và `OUT_allocready` | Thiếu tên dây ở mức module cha: `io_busy` của tracker nối vào `_cmd_tracker_io_busy` (StoreController.sv:511, khai báo sv:184) trước khi OR tại sv:528; tương tự `io_alloc_ready` nối vào `_cmd_tracker_io_alloc_ready` (StoreController.sv:504, khai báo sv:183). Các sơ đồ Khối 3/Khối 4 đều dẫn sv:183. | Thêm trích dẫn: nhãn `E15` → "`io_busy = cmds_0_valid` (sv:134) → `_cmd_tracker_io_busy` (StoreController.sv:511)"; `OUT_allocready` bổ sung "(StoreController.sv:504, khai báo sv:183)". | **ĐÃ SỬA** — `E15` bổ sung "→ `_cmd_tracker_io_busy` (StoreController.sv:511, khai báo sv:184)"; `OUT_allocready` bổ sung "(nối tại StoreController.sv:504, khai báo sv:183)". |
| 8 | Minor | xml | `lg_sw_trk`, `lg_sw_fsm`, `lg_sw_inq`, `lg_sw_dmagen`, `lg_sw_port`, `lg_sw_gray`, `lg_sw_note` | 7 ô màu mẫu của phần chú giải không có `fontFamily=Helvetica` trong `style` (các ô này nhãn rỗng nên không lệch hiển thị, nhưng vi phạm quy ước font đồng nhất toàn hình). | Thêm `fontFamily=Helvetica;` vào `style` của 7 ô mẫu. | **ĐÃ SỬA** — thêm `fontFamily=Helvetica;` vào 7 ô mẫu chú giải; kiểm lại: 0 cell còn thiếu Helvetica. |

**Ghi chú không tính là finding (đã kiểm và chấp nhận):**
- Hộp ghi chú `NOTE_assert` và ô mẫu `lg_sw_note` dùng `#f5f5f5/#999999` — màu này không nằm trong bảng màu chuẩn 8 dòng, nhưng đã có tiền lệ trong `sodokhoi_4_dma_request_gen.drawio` và được chú giải rõ là "ghi chú assertion mô phỏng". Đề nghị bổ sung dòng "Ghi chú/annotation `#f5f5f5`/`#999999`" vào bảng màu trong `PLAN_StoreController_Doc.md` thay vì sửa hình.
- `IN_fsm` tô cam (Khối 3) cho `io_alloc_valid` dù biểu thức sv:237 gồm cả `_cmd_q_io_deq_valid` (Khối 6) và `DoConfig` (Khối 1): đây là quy ước sở hữu tín hiệu đã dùng thống nhất trong `sodokhoi_3_control_fsm.drawio` (sv:237, 503), và biểu thức đầy đủ đã được in trên hộp nên không gây hiểu lầm.
- `IN_dmagen` tô tím (Khối 4) cho `io_alloc_bits_bytes_to_read`: khớp với `sodokhoi_4_dma_request_gen.drawio` (hộp `OUT_trk` khai báo Khối 4 là nguồn, sv:506).

**Các hạng mục đã kiểm và KHÔNG phát hiện lỗi:**
- **A (rtl-fact)** — Toàn bộ tên tín hiệu, độ rộng và biểu thức khớp RTL: `io_alloc_bits_tag_rob_id[5:0]`, `io_alloc_bits_bytes_to_read[13:0]`, `io_completed_bits[5:0]` (StoreController.sv:175); `_GEN_0` (sv:99), `_GEN` (sv:82), `io_cmd_completed_valid_0 = cmds_0_valid & cmds_0_bytes_left == 14'h0` (sv:81), phương trình sv:103, nạp tag sv:104-105, trừ 1 sv:106-107, nạp `bytes_to_read` sv:108-109, 4 assign đầu ra sv:131-134. Mọi số dòng `sv:NN` in trên hình đều đúng vị trí thực tế. Ghi chú "thứ tự ưu tiên: phản hồi thắng nạp mới" (sv:106-109) và "`bytes_left` đếm số lượt phản hồi, không phải số byte" là chính xác và trùng kết luận §4 của PLAN. Ghi chú assertion A1 (sv:85-90), A2 (sv:91-96), bản lặp `assert__assert` (sv:101-102) và bao `ifndef SYNTHESIS` (sv:83-98) đều đúng. Không phát hiện tín hiệu/nhánh bịa. Ngoài `clock`/`reset` (finding #2), không cổng RTL nào bị thiếu; khối `RANDOMIZE_REG_INIT` (sv:111-130) được lược bỏ hợp lý vì không tổng hợp.
- **B (color-block)** — `D1`, `P1`, `P2`, `P3`, `P_SLOT`, `D2` và `hdr_proc` đều `#d5e8d4`/`#82b366` (Khối 5, đúng); `IN_fsm` `#ffe6cc`/`#d79b00`; `IN_inq` `#dae8fc`/`#6c8ebf`; `IN_dmagen` `#e1d5e7`/`#9673a6`; `IN_resp`, `IN_cplrdy` `#fff2cc`/`#d6b656` (cổng vào ngoài, đúng); `OUT_allocready` tô màu khối đích Khối 3 (đúng quy tắc); `OUT_completed` tô xanh lá vì chỉ Khối 5 lái `io_completed_valid/bits` (StoreController.sv:509-510, đúng); `OUT_busy` tô `#bac8d3`/`#23445d` vì `io_busy` do 2 khối lái (sv:528, đúng).
- **C (color-bus)** — Kiểm tra 16/16 edge: `E1`=#d79b00 (nguồn Khối 3), `E2`=#6c8ebf (Khối 6), `E3`=#9673a6 (Khối 4), `E4`,`E5`=#d6b656 (cổng ngoài), `E6`–`E16`=#82b366 (nguồn Khối 5, gồm cả 3 edge đi ra `OUT_allocready`/`OUT_completed`/`OUT_busy` — đúng quy tắc "màu theo khối NGUỒN"). Không có edge sai màu.
- **D (xml)** — 54 cell, 16 edge; toàn bộ `source=`/`target=` trỏ tới id có thật, không edge nào thiếu đầu nối; id đặt có nghĩa (`IN_*`, `P*`, `D*`, `OUT_*`, `E*`, `lg_*`); nhãn edge dùng đúng tên tín hiệu RTL và có chú thích độ rộng ở mọi bus > 1 bit (`[5:0]`, `[13:0]`, `14'h1`). Trừ 7 ô mẫu chú giải (finding #8), mọi cell có nhãn đều dùng `fontFamily=Helvetica`.
- **E (citation)** — Kiểm đếm chuỗi `.scala` trong file `.drawio`: **0 lần xuất hiện**. Không có "StoreController.scala", "DMACommandTracker.scala", "Decoupled.scala". Sơ đồ trích dẫn nhất quán theo `sv:NN` (nội module) và `StoreController.sv:NN` (nối dây) đúng quy ước dự án.

## Kết luận

Sơ đồ có chất lượng kỹ thuật cao: bảng màu khối, màu bus và tính toàn vẹn XML đạt 100%, không vi phạm quy ước trích dẫn `.scala`, và mọi số dòng RTL trích dẫn đều chính xác. Tổng cộng **8 finding: 1 Critical, 1 Major, 6 Minor**.

- **Critical (1)**: nhãn `OUT_allocready` mô tả sai vai trò của `_cmd_tracker_io_alloc_ready` — sv:305 là điều kiện giữ trạng thái FSM, không phải điều kiện dequeue `cmd_q` (dequeue thật ở sv:446 và không dùng tín hiệu này).
- **Major (1)**: thiếu cổng `clock`/`reset` (StoreController.sv:501-502) cho một khối tuần tự, trong khi `reset` đã xuất hiện trong phương trình vẽ ở `P3`.
- **Minor (6)**: điều kiện hình thoi `D1` thiếu vế `io_alloc_valid`; `P1` lược `~reset`; `P2` chưa nêu khả năng cuộn vòng bộ đếm; nhãn nhánh Sai `E13` thiếu trường hợp slot rỗng; thiếu tên dây mức cha `_cmd_tracker_io_busy`/`_cmd_tracker_io_alloc_ready`; 7 ô mẫu chú giải thiếu `fontFamily=Helvetica`.

Khuyến nghị: sửa finding #1 và #2 trước khi đưa sơ đồ vào tài liệu chính thức; các finding Minor gộp vào lượt chỉnh sửa tiếp theo. **Người kiểm không sửa file `.drawio`** theo đúng quy ước thư mục `verify/`.

## Lần sửa 1 — 2026-08-04

Đã đọc lại toàn bộ `DMACommandTracker_1.sv` (136 dòng) và các dòng `StoreController.sv:183-184, 229, 237, 305-308, 446, 500-512, 528` để tự kiểm chứng từng finding trước khi sửa.

**Kết quả kiểm chứng: 8/8 finding XÁC NHẬN, 0 finding bị bác bỏ.**

- Finding #1 (Critical) — xác nhận: `StoreController.sv:305` là `else if (~_cmd_q_io_deq_valid | DoConfig | ~(cmd_tracker_io_alloc_valid & _cmd_tracker_io_alloc_ready)) begin` với thân rỗng ở sv:306, tức nhánh GIỮ NGUYÊN `control_state`; nhánh `else` sv:307-308 mới ghi `control_state`. Điều kiện dequeue thật là `.io_deq_ready` tại sv:446, không chứa `_cmd_tracker_io_alloc_ready`.
- Finding #2 (Major) — xác nhận: `clock`/`reset` là cổng thực của module (sv:65-66), nối tại `StoreController.sv:501-502`, và `reset` là số hạng trong phương trình sv:103.
- Findings #3–#8 (Minor) — xác nhận toàn bộ; đều là sửa nhãn/chú thích/thuộc tính style, chi phí thấp nên đã áp dụng hết, không bỏ qua mục nào.

**Thay đổi bố cục kèm theo (để chứa thêm nội dung mà không chồng lấn):**

| Phần tử | Trước | Sau |
|---|---|---|
| `IN_clk` (mới) | — | x=60, y=230, 260×54 |
| `E_clk` (mới) | — | `IN_clk` → `P_SLOT`, `strokeColor=#d6b656`, waypoint (345,257)-(345,136)-(1170,136) |
| `D1` | 200×120 @ (370,150) | 240×130 @ (370,150), `fontSize` 11 → 10 |
| `P1` | 300×140 | 300×170 |
| `P2` | 300×190 | 300×225 |
| `OUT_allocready` | 250×90 @ (1400,150) | 300×130 @ (1360,150) |
| `NOTE_assert` | 290×260 @ (1370,265) | 300×235 @ (1360,290) |
| Điểm nối đã chỉnh theo | `E2` entryY 0.21→0.17; `E3` entryY 0.86→0.71; `E9` exitY 0.2→0.165; `E10` exitY 0.13→0.11; `E13` entryY 0.25→0.21 | |
| Waypoint đã chỉnh | `E5` y=700→730; `E6` (470,285),(700,285)→(490,290),(700,290); `E7` x=470→490 và x=1525→1510 | |

**Kiểm tra sau khi sửa (đạt):**

```
cells: 56 dup: [] missing: []
edges: 17
no-helvetica: []
scala count: 0
```

Ngoài ra đã quét chồng lấn hộp: không có cặp `vertex` nào giao nhau. Quy ước màu khối/màu bus/màu nhãn nhánh Đúng-Sai giữ nguyên, không phần tử nào bị đổi màu.
