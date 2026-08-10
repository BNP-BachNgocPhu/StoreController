# Kiểm tra sơ đồ: sodokhoi_2_config_cache.drawio

**Ngày kiểm:** 2026-08-04
**RTL đối chiếu:**
- `StoreController.sv` — đã đọc đầy đủ các vùng liên quan: `sv:150-380` (khai báo cổng
  ra, khai báo 12 thanh ghi cấu hình `sv:191-204`, wire dẫn xuất `sv:209-239`, khối
  `always @(posedge clock)` gồm reset `sv:275-295` và toàn bộ điều kiện latch
  `sv:309-331`, phần `ENABLE_INITIAL_REG_` `sv:352-379`) và `sv:495-533` (instance
  `cmd_tracker`, toàn bộ `assign` cổng ra `sv:513-532`).
- Tham chiếu chéo quy ước loạt sơ đồ: `sodokhoi_1_command_decode_classify.drawio`,
  `sodokhoi_3_control_fsm.drawio`, `sodokhoi_4_dma_request_gen.drawio`,
  `sodokhoi_6_input_queue.drawio`, `StoreController.md`, `PLAN_StoreController_Doc.md`.
- Sơ đồ kiểm: `sodokhoi_2_config_cache.drawio` — đọc toàn bộ 109 dòng XML.

## Tên ↔ nội dung

Tiêu đề "SƠ ĐỒ KHỐI HOẠT ĐỘNG — Khối 2: Config cache (Chốt tham số cấu hình)" phản ánh
đúng nội dung: sơ đồ mô tả đường latch 12 thanh ghi cấu hình từ `rs1`/`rs2` khi
`DoConfig & control_state==IDLE`. Tuy nhiên phụ đề nêu "3 nhóm điều kiện riêng biệt"
trong khi thân sơ đồ (hộp `P1`) lại liệt kê 4 nhóm A–D, và RTL cũng có đúng 4 điều kiện
latch độc lập — phụ đề mâu thuẫn với chính nội dung bên trong (xem finding #2).

## Findings (11)

| # | Mức | Loại | Phần tử | Vấn đề | Cách sửa đúng | Xử lý |
|---|-----|------|---------|--------|----------------|-------|
| 1 | Critical | rtl-fact | (thiếu hộp OUTPUT + edge) | Sơ đồ **thiếu hoàn toàn** đường ra ngoài module do chính Khối 2 lái: `io_counter_event_signal_13 = \|pool_stride` (`sv:531`, khai báo cổng `sv:179`). Đây là nguồn lái **duy nhất** từ thanh ghi `pool_stride` của Config cache; `sodokhoi_3_control_fsm.drawio` (hộp `OUT_cnt`) đã ghi rõ "signal_13 do Config cache lái", nên việc Khối 2 không vẽ là mất một đường dữ liệu ra ngoài module. | Thêm hộp OUTPUT `OUT_evt` nhãn `Cổng ra ngoài module — io_counter_event_signal_13 (sv:179, 531) = \|pool_stride`, kèm edge từ `OUT_cfg`/`P1` sang, strokeColor `#36393d` (màu khối nguồn = Khối 2). Màu hộp: theo cách xử lý nhóm counter-event ở `sodokhoi_3`/`sodokhoi_4` thì tô xám `#bac8d3`/`#23445d`; nếu áp dụng nghiêm quy tắc "1 khối lái ⇒ màu khối đó" thì tô `#cdeb8b`/`#36393d` — chọn 1 phương án và ghi chú lý do ngay trong hộp như các sơ đồ khác đã làm. | **ĐÃ SỬA** — thêm hộp `OUT_evt` (xám `#bac8d3`/`#23445d`, ghi chú lý do tô xám) + edge `E6` từ `P1`, strokeColor `#36393d`. |
| 2 | Critical | rtl-fact | `subtitle` | Phụ đề ghi "chốt vào 12 thanh ghi cấu hình theo **3 nhóm điều kiện riêng biệt**". RTL có **4** điều kiện latch độc lập: `sv:309` (nhóm A), `sv:315` (acc_scale + sentinel), `sv:321` (nhóm pool_out_dim/orows/ocols), `sv:326` (nhóm porows/pocols/upad/lpad). Hộp `P1` cũng liệt kê 4 nhóm A–D ⇒ phụ đề sai và tự mâu thuẫn. | Sửa phụ đề thành "…chốt vào 12 thanh ghi cấu hình theo **4 nhóm điều kiện riêng biệt** (sv:309, 315, 321, 326)". | **ĐÃ SỬA** — phụ đề ghi "4 nhóm điều kiện riêng biệt (sv:309, 315, 321, 326)". |
| 3 | Critical | rtl-fact | `P1` — nhãn Nhóm C và Nhóm D | Điều kiện nhóm C ghi "(chỉ khi `pool_stride\|pool_size≠0`)" và nhóm D ghi "(chỉ khi `pool_stride≠0`)" — dùng **tên thanh ghi**. RTL `sv:321` dùng `\|{rs1[5:4], rs1[7:6]}` và `sv:326` dùng `\|rs1[5:4]`, tức là **trường của lệnh đang ở đầu hàng đợi**, KHÔNG phải giá trị thanh ghi (thanh ghi tại sườn xung đó vẫn giữ giá trị cũ của lần CONFIG trước). Đọc theo hình sẽ triển khai sai chức năng khi hai lần CONFIG liên tiếp có `pool_stride` khác nhau. | Sửa thành: Nhóm C "(chỉ khi `rs1[5:4] \| rs1[7:6] ≠ 0` — trường pool_stride/pool_size của **chính lệnh CONFIG này**, sv:321)"; Nhóm D "(chỉ khi `rs1[5:4] ≠ 0`, sv:326)". | **ĐÃ SỬA** — nhóm C/D nay ghi điều kiện theo `rs1[5:4]`/`rs1[7:6]` kèm chú thích "trường của chính lệnh CONFIG, không phải giá trị thanh ghi". |
| 4 | Critical | rtl-fact | `OUT_cfg` — dòng mô tả `stride` | Ghi "`stride` [40b]: bước địa chỉ giữa các beat **(mode tuyến tính)**". RTL `sv:514` dùng `stride` ở **cả hai** nhánh không-spad: nhánh pooling/1D `rs1[39:0] + (porow_counter*pool_out_dim + pocol_counter)*stride` và nhánh tuyến tính `rs1[39:0] + row_counter*stride`; ngược lại khi `dst_is_spad==1` thì **không dùng** thanh ghi `stride` mà lấy `rs1[63:32]`. Mô tả hiện tại vừa thiếu vừa gây hiểu sai phạm vi sử dụng. | Sửa thành: "`stride` [40b]: bước địa chỉ ngoài, dùng cho **cả** nhánh tuyến tính và nhánh pooling/1D của `io_dma_req_bits_vaddr` (sv:514); **không** dùng khi `dst_is_spad==1` (khi đó stride lấy từ `rs1[63:32]`)". | **ĐÃ SỬA** — mô tả `stride` viết lại đúng phạm vi dùng (cả hai nhánh không-spad; `dst_is_spad==1` dùng `rs1[63:32]`). |
| 5 | Major | color-block | `OUT_cfg` (fillColor=#cdeb8b, strokeColor=#36393d) | Hộp nằm trong cột OUTPUT nhưng lại tô màu **khối nguồn** (Khối 2 – lime), vi phạm quy tắc "hộp OUTPUT tô màu KHỐI ĐÍCH". Quy ước này đã được áp dụng nhất quán ở các sơ đồ khác cùng loạt: `sodokhoi_3` có `OUT_q` `#dae8fc`, `OUT_trk` `#d5e8d4`, `OUT_dma` `#e1d5e7`; `sodokhoi_6` có `OUT_cfg` `#cdeb8b` (đích là Khối 2). Đích thực tế của 12 thanh ghi là Khối 3 (Control FSM: `sv:300, 302, 308, 265-266, 334-349`) và Khối 4 (DMA Request Generation: `sv:506, 514, 520, 522-523, 526-527`). | Tách thành 2 hộp OUTPUT: (a) "Control FSM (Khối 3)" `fillColor=#ffe6cc; strokeColor=#d79b00` chứa `pool_stride, pool_size, pool_porows, pool_pocols, pool_orows, pool_ocols`; (b) "DMA Request Generation (Khối 4)" `fillColor=#e1d5e7; strokeColor=#9673a6` chứa `stride, activation, acc_scale, pool_out_dim, pool_upad, pool_lpad` (+ các thanh ghi pool dùng chung nếu muốn lặp lại). Cả hai edge tới vẫn giữ `strokeColor=#36393d` (màu Khối 2 – nguồn). | **ĐÃ SỬA (cách sửa điều chỉnh)** — tách `OUT_cfg` thành `OUT_fsm` (`#ffe6cc`/`#d79b00`) và `OUT_dma` (`#e1d5e7`/`#9673a6`). Khác đề xuất: `OUT_dma` liệt kê ĐỦ 12 thanh ghi (khớp `IN_cfg` của `sodokhoi_4`, vì `sv:506/520/224` cho thấy Khối 4 đọc cả `pool_porows/pocols/orows/ocols`), `OUT_fsm` liệt kê 6 thanh ghi pooling (khớp `IN_cfg` của `sodokhoi_3`). Hai edge `E5a`/`E5b` giữ `#36393d`. |
| 6 | Minor | rtl-fact | `P1` — Nhóm A, mục `stride` | Ghi "`stride ← rs2[31:0]`" nhưng không nêu phép mở rộng bit: RTL `sv:310` là `stride <= {8'h0, rs2[31:0]}` vào thanh ghi 40 bit ⇒ 8 bit cao luôn bằng 0. | Ghi rõ "`stride[39:0] ← {8'h0, rs2[31:0]}` (sv:310) — 8 bit cao luôn 0". | **ĐÃ SỬA** — `stride[39:0] ← {8'h0, rs2[31:0]}` (sv:310), ghi rõ 8 bit cao luôn 0. |
| 7 | Minor | rtl-fact | `P1` / `OUT_cfg` — mục `activation` | Ghi "`activation ← rs1[3:2]`" và "[3b]" nhưng không nêu `sv:311`: `activation <= {1'h0, rs1[3:2]}` ⇒ `activation[2]` **luôn bằng 0** trên build này (chỉ 2 bit act được nạp). | Ghi rõ "`activation[2:0] ← {1'h0, rs1[3:2]}` (sv:311) — bit [2] hằng 0, chỉ 2 bit mã activation được nạp". | **ĐÃ SỬA** — `activation[2:0] ← {1'h0, rs1[3:2]}` (sv:311), ghi rõ bit [2] hằng 0. |
| 8 | Minor | xml | Các edge `E1a, E1b, E2, E2b, E5` và các hộp `IN_*`, `OUT_cfg` | Thiếu neo dòng `sv:` cho từng tín hiệu, khác quy ước đã dùng ở `sodokhoi_3`/`sodokhoi_4`/`sodokhoi_6` (mỗi tín hiệu đều kèm `(sv:NNN)`). Riêng `P1` ghi "RegInit = 0, sv:309-330" — giá trị reset về 0 thực tế nằm ở `sv:277-290`, không nằm trong dải 309-330. | Bổ sung neo dòng: `DoConfig (sv:225)`, `control_state (sv:190)`, `_cmd_q_io_deq_valid (sv:185)`, `_cmd_q_io_deq_bits_cmd_rs1/rs2 (sv:187-188)`, 12 thanh ghi `(sv:191-204)`; sửa chú thích `P1` thành "reset về 0 tại sv:277-290; điều kiện latch sv:309-331". | **ĐÃ SỬA** — bổ sung neo `sv:` cho toàn bộ tín hiệu ở `IN_*`, `D1`, các edge và hộp OUTPUT; chú thích `P1` sửa thành "đặt về 0 khi reset — sv:277-290; điều kiện latch — sv:309-331". |
| 9 | Minor | xml | `IN_pay`, `E2`, `E2b`, `D1` | Dùng tên rút gọn `io_deq_valid`, `io_deq_bits_cmd_rs1[63:0]`, `cmd_q.deq_valid`, `rs1[63:0]` thay cho tên tín hiệu RTL đầy đủ `_cmd_q_io_deq_valid`, `_cmd_q_io_deq_bits_cmd_rs1[63:0]`, `_cmd_q_io_deq_bits_cmd_rs2[63:0]` (`sv:185, 187, 188`); `sodokhoi_4` dùng tên đầy đủ ⇒ không nhất quán. Nhãn `cmd_q.deq_valid` còn mang cú pháp chấm kiểu Chisel, không phải tên trong RTL. | Đổi sang tên RTL đầy đủ ở hộp `IN_pay`, nhãn `E2`, `E2b` và trong hình thoi `D1`. | **ĐÃ SỬA** — dùng tên RTL đầy đủ `_cmd_q_io_deq_valid`, `_cmd_q_io_deq_bits_cmd_rs1[63:0]`, `_cmd_q_io_deq_bits_cmd_rs2[63:0]` ở `IN_pay`, `D1`, `E2`, `E2b`; bỏ cú pháp chấm kiểu Chisel. |
| 10 | Minor | xml | `E5` (nhãn "stride, activation, acc_scale, pool_stride/size/out_dim/porows/pocols/orows/ocols/upad/lpad") | Nhãn edge liệt kê 12 tín hiệu nhiều bit nhưng không ghi độ rộng bit (độ rộng chỉ có trong hộp `OUT_cfg`). | Ghi độ rộng ngay trên nhãn hoặc tách thành 2 edge theo 2 hộp OUTPUT của finding #5: `stride[39:0], activation[2:0], acc_scale[35:0], pool_out_dim[7:0], pool_upad[1:0], pool_lpad[1:0]` và `pool_stride[1:0], pool_size[1:0], pool_porows[7:0], pool_pocols[7:0], pool_orows[7:0], pool_ocols[7:0]`. | **ĐÃ SỬA** — tách thành `E5a`/`E5b`, mỗi nhãn ghi đủ độ rộng bit từng tín hiệu. |
| 11 | Minor | xml | `E4` ("Sai: giữ giá trị cũ (registers hold)") | Nhánh SAI của hình thoi `D1` lại trỏ **vào** hộp `P1` (khối thực hiện latch), dễ gây hiểu nhầm là nhánh sai vẫn đi vào đường chốt. | Cho `E4` trỏ tới một hộp/ghi chú riêng "Giữ nguyên 12 thanh ghi (không có mệnh đề gán ⇒ register hold)", hoặc dùng self-loop trên `D1`; giữ `strokeColor=#36393d`. | **ĐÃ SỬA** — thêm hộp `P_hold` ("Giữ nguyên 12 thanh ghi… register hold, sv:309-331") tại (400,330); `E4` nay trỏ `D1 → P_hold`, giữ `strokeColor=#36393d`, `fontColor=#a50e0e`. |

## Kết luận

Sơ đồ đúng ở phần cốt lõi nhất: **toàn bộ 12 phép trích bit-field đều khớp RTL 100%**
(`stride←rs2[31:0]`, `activation←rs1[3:2]`, `pool_stride←rs1[5:4]`, `pool_size←rs1[7:6]`,
`acc_scale←{rs1[23:20], rs2[63:32]}` với sentinel `0xFFFFFFFF`, `pool_out_dim←rs1[31:24]`,
`pool_orows←rs1[55:48]`, `pool_ocols←rs1[63:56]`, `pool_porows←rs1[39:32]`,
`pool_pocols←rs1[47:40]`, `pool_upad←rs1[9:8]`, `pool_lpad←rs1[11:10]` — đối chiếu
`sv:310-330`); độ rộng 12 thanh ghi trong `OUT_cfg` khớp `sv:191-204`; điều kiện chung
trong hình thoi `D1` khớp `sv:309`.

Các hạng mục đã kiểm và **ĐẠT**:
- **Màu bus (C):** 7/7 edge đều tô đúng màu khối NGUỒN — `E1a` `#10739e` (Khối 1),
  `E1b` `#d79b00` (Khối 3), `E2`/`E2b` `#6c8ebf` (Khối 6), `E3`/`E4`/`E5` `#36393d`
  (Khối 2). Không có edge sai màu.
- **Màu hộp INPUT và hộp xử lý (B):** `IN_dec` `#b1ddf0`/`#10739e`, `IN_fsm`
  `#ffe6cc`/`#d79b00`, `IN_pay` `#dae8fc`/`#6c8ebf` — đúng màu khối nguồn; `D1` và `P1`
  đúng màu chính Khối 2 `#cdeb8b`/`#36393d`. Chỉ có `OUT_cfg` sai (finding #5).
- **Toàn vẹn XML (D):** 7/7 edge đều có `source=` và `target=` trỏ tới id có thật
  (`IN_dec`, `IN_fsm`, `IN_pay`, `D1`, `P1`, `OUT_cfg`); id đặt có nghĩa; mọi cell có
  văn bản đều dùng `fontFamily=Helvetica`.
- **Quy ước trích dẫn (E):** **KHÔNG** có bất kỳ chuỗi `.scala` nào trong file (kiểm
  bằng `grep -c "scala"` = 0) — tuân thủ quyết định 2026-08-04.

Tổng: **11 finding — 4 Critical, 1 Major, 6 Minor.** Bốn finding Critical (thiếu đường
ra `io_counter_event_signal_13`; phụ đề "3 nhóm" sai; điều kiện nhóm C/D ghi theo tên
thanh ghi thay vì trường `rs1` của lệnh; mô tả phạm vi dùng `stride` sai) cần sửa trước
khi đưa sơ đồ vào báo cáo. Theo quy ước thư mục `verify/`, báo cáo này **không** tự sửa
file `.drawio`.

## Lần sửa 1 — 2026-08-04

Đã áp dụng toàn bộ 11 finding lên `sodokhoi_2_config_cache.drawio`.

- **Bước xác nhận (đọc lại RTL độc lập):** cả 4 finding Critical và 1 finding Major đều
  được kiểm chứng lại trực tiếp trên `StoreController.sv` và **XÁC NHẬN đúng**:
  `sv:531` (`io_counter_event_signal_13 = |pool_stride`) và khai báo cổng `sv:179`;
  bốn điều kiện latch độc lập tại `sv:309, 315, 321, 326`; `sv:321` dùng
  `|{rs1[5:4], rs1[7:6]}` và `sv:326` dùng `|rs1[5:4]` (trường của lệnh, không phải
  thanh ghi); `sv:514` dùng thanh ghi `stride` ở cả hai nhánh không-spad và dùng
  `rs1[63:32]` khi `dst_is_spad==1`; `OUT_cfg` cũ tô màu khối nguồn thay vì khối đích.
  **Không có finding nào bị BÁC BỎ.**
- **Đã sửa:** 4 Critical (#1-#4), 1 Major (#5), 6 Minor (#6-#11) — tổng 11/11.
- **Bác bỏ:** 0. **Bỏ qua:** 0.
- **Điều chỉnh so với đề xuất của báo cáo:**
  - #1: chọn phương án tô **xám** `#bac8d3`/`#23445d` cho `OUT_evt` để đồng bộ với
    `sodokhoi_3` (`OUT_cnt`) và `sodokhoi_4` (`OUT_evt`), kèm ghi chú lý do ngay trong hộp.
  - #5: `OUT_dma` liệt kê đủ 12 thanh ghi thay vì 6, do `sv:506`, `sv:520` và `sv:224`
    chứng minh Khối 4 cũng đọc `pool_porows/pool_pocols/pool_orows/pool_ocols`.
- **Thay đổi bố cục kèm theo:** `hdr_proc` mở rộng (440→1140), `D1` dời sang
  (410,150,200x120), `P1` mở rộng (660,125,480x400, fontSize 10) để chứa neo dòng mới,
  cột OUTPUT dời sang x=1200 với ba hộp `OUT_fsm`/`OUT_dma`/`OUT_evt`, chú giải bổ sung
  hai mục (tím = Khối 4 đích, xám = nhóm counter-event) và một dòng quy tắc tô hộp
  INPUT/OUTPUT.
- **Kết quả kiểm tra sau khi sửa:** `cells: 39  dup: []  missing: []`;
  `grep -c scala sodokhoi_2_config_cache.drawio` = `0`; mọi cell có văn bản đều
  `fontFamily=Helvetica`.
