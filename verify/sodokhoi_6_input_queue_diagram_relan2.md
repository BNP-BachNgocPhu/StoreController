# Tái kiểm lần 2: sodokhoi_6_input_queue.drawio

**Ngày kiểm:** 2026-08-04
**RTL đối chiếu:**
- `Queue2_GemminiCmd.sv` — đọc toàn bộ 278/278 dòng (bảng cổng sv:59-168; `_ram_ext_R0_data`/`wrap`/`wrap_1`/`maybe_full` sv:170-173; `ptr_match`/`empty`/`full`/`do_enq`/`do_deq` sv:174-178; `always @(posedge clock)` sv:179-193; instance `ram_ext` sv:214-223; `io_enq_ready`/`io_deq_valid` sv:224-225; 51 phép cắt bit sv:226-276)
- `ram_2x274.sv` — đọc toàn bộ 35/35 dòng (chỉ thị `// VCS coverage exclude_file` sv:2; cổng sv:3-12; `Memory[0:1]` sv:14; ghi đồng bộ sv:15-18; đọc tổ hợp sv:33)
- `StoreController.sv` — đọc sv:55-184 (bảng cổng module), sv:185-344 (khai báo wire/reg, `dst_is_spad` sv:220, `_blocks_T_1/_3` sv:221-222, `DoConfig` sv:225, `io_dma_req_valid_0` sv:229, `_io_dma_req_bits_len_T_5` sv:235, `cmd_tracker_io_alloc_valid` sv:237, `_GEN_15` sv:265, FSM và chốt cấu hình sv:274-343), sv:385-534 (instance `cmd_q` sv:390-499, `cmd_tracker` sv:500-512, các assign ra ngoài sv:513-532)
- Toàn bộ 248 dòng XML của `sodokhoi_6_input_queue.drawio` (67 mxCell = 44 vertex + 21 edge + 2 cell gốc)

## Trạng thái các finding lần 1

| # lần 1 | Mức | Đã xử lý đúng? | Ghi chú |
|---|---|---|---|
| 1 | Critical | **ĐÚNG** | `OUT_fsm` đã bỏ sv:229 và sv:237, chỉ còn "(sv:305, 307-308)" — khớp `else if (~_cmd_q_io_deq_valid \| DoConfig \| ~(cmd_tracker_io_alloc_valid & _cmd_tracker_io_alloc_ready))` sv:305 và `control_state <= _last_row_T_30 ? {1'h1, \|pool_stride} : 2'h1` sv:307-308. Hộp mới `OUT_dmareq_valid` (x=1410, y=752, 270×80) chép đúng nguyên văn sv:229, dẫn đúng sang sv:513, tô xám `#bac8d3/#23445d` (≥2 khối lái ⇒ đúng quy ước 2). Cạnh `E_dmareqvalid` xuất phát từ `P_hs` (nơi sinh `io_deq_valid`, sv:225), `strokeColor=#6c8ebf` = màu khối nguồn ⇒ đúng quy ước 4 |
| 2 | Major | **ĐÚNG** (kèm 1 nit mới) | Mục `cmd_tracker_io_alloc_valid (sv:237) → io_alloc_valid (sv:503)` đã nằm trong `OUT_tracker` màu `#d5e8d4/#82b366`; đối chiếu sv:237 và sv:503 khớp. Nit: nhãn `E_tracker` được thêm `io_deq_valid` nhưng cạnh này xuất phát từ `P_unpack` — xem finding mới M2 |
| 3 | Major | **ĐÚNG** (kèm 1 nit mới) | `OUT_dmagen` nay ghi `cmd_rs1[63:0] → vaddr (sv:514: [31:0] và [63:32] khi dst_is_spad=1, [39:0] khi =0)` — khớp nguyên văn sv:514; `cmd_rs2[38:0] → laddr_* (sv:515-520) và len (sv:524 qua [38:32])` — khớp sv:515-520, sv:235, sv:524. Nhãn `E_dmagen` đã đồng bộ `cmd_rs1[63:0], cmd_rs2[38:0]`. Nit về vị trí trích dẫn bit [29]: xem M1 |
| 4 | Major | **ĐÚNG** | Đếm lại bảng cổng sv:67-118: 32 (inst) + 64 + 64 + 105 (37 trường status) + 6 (rob_id_bits) + 2 (from_*) = **273 bit**; không tồn tại cổng `io_cmd_bits_rob_id_valid`; `io_enq_bits_rob_id_valid` được buộc `1'h1` tại sv:442 ⇒ 274 bit/phần tử. Chú giải `lg_lb_ext` nay ghi đúng như vậy |
| 5 | Minor | **ĐÚNG** | `OUT_fsm` + cạnh mới `E_fsmcnt` (`P_unpack` → `OUT_fsm`, `#6c8ebf`) ghi `cmd_rs2[53:48] → row_counter[11:0]` (khớp sv:318 và `_row_counter_max_T_1` sv:269) và `cmd_rs2[38:32] qua _blocks_T_3[6:0] (sv:222) → block_counter[7:0]` (khớp sv:319 qua `_last_block_T` sv:233 / `_GEN_10` sv:234) |
| 6 | Minor | **ĐÚNG** | `IN_cmd` nay ghi "sv:394-445; sv:393 là io_enq_ready → io_cmd_ready, thuộc chiều ngược lại" — khớp sv:393-445 |
| 7 | Minor | **ĐÚNG** | `OUT_dec` tách "funct[6:0] → dst_is_spad (sv:220, chỉ so sánh funct == 7'h17) VÀ DoConfig (sv:225)" và "cmd_rs1[1:0] → chỉ DoConfig (sv:225)" — khớp sv:220 và sv:225 |

**Kết quả: 7/7 finding lần 1 đã được xử lý đúng, 0 finding bị xử lý sai hoặc bỏ sót.**

## Finding MỚI (7)

| # | Mức | Loại | Phần tử | Vấn đề | Cách sửa đúng |
|---|-----|------|---------|--------|----------------|
| M1 | Minor | rtl-fact | `OUT_dmagen` | Hộp ghi "io_dma_req_bits_laddr_* (sv:515-520: [31], [30], **[29]**, [25:14], [13], [12:0])". Trong dải sv:515-520 chỉ tìm thấy `[31]` (sv:515), `[30]` (sv:516), `[25:14]` (sv:518), `[13]` (sv:519), `[12:0]` (sv:520). Bit `[29]` KHÔNG xuất hiện ở dải này: nó nằm tại sv:232 (`io_dma_req_bits_laddr_read_full_acc_row_0 = _GEN_9 \| _cmd_q_io_deq_bits_cmd_rs2[29]`), sv:517 chỉ gán lại wire đó ra cổng | Sửa thành: "(sv:515-520; riêng bit [29] tại sv:232 → gán ra cổng ở sv:517)" |
| M2 | Minor | rtl-fact | Nhãn cạnh `E_tracker` (`P_unpack` → `OUT_tracker`) | Nhãn nay là "io_deq_valid, rob_id_bits[5:0], cmd_rs2[53:48], cmd_rs2[38:32]", nhưng cạnh này xuất phát từ hộp `P_unpack` (giải nén `_ram_ext_R0_data`, Queue2_GemminiCmd.sv:226-276). `io_deq_valid` KHÔNG do khối giải nén sinh ra mà do `P_hs` sinh (`io_deq_valid = ~empty`, sv:225). Sơ đồ tự mâu thuẫn: bốn cạnh khác mang `io_deq_valid` (`E_busy`, `E_deqvalid`, `E_dmareqvalid`) đều xuất phát từ `P_hs` | Bỏ "io_deq_valid" khỏi nhãn `E_tracker` và thêm 1 cạnh riêng `P_hs` → `OUT_tracker` nhãn `io_deq_valid`, `strokeColor=#6c8ebf` (giống cách đã xử lý cho `OUT_dmareq_valid`) |
| M3 | Minor | layout | Cột OUTPUT: `OUT_fsm`, `OUT_dmagen`, `OUT_tracker`, `OUT_dmareq_valid` | Hình học KHÔNG chồng lấn (đã kiểm 44/44 vertex), nhưng lượng chữ vượt chiều cao hộp trong khi khe hở dọc giữa các hộp chỉ 4-7 px, nên chữ (verticalAlign=middle, không clip) sẽ tràn sang hộp kế cận: `OUT_dmagen` ≈9 dòng/80 px (thiếu ≈39 px), `OUT_tracker` ≈9 dòng/82 px (thiếu ≈37 px), `OUT_dmareq_valid` ≈8 dòng/80 px (thiếu ≈26 px), `OUT_fsm` ≈7 dòng/72 px (thiếu ≈20 px); khe hở `OUT_cfg→OUT_dmagen` = 6 px, `OUT_dmagen→OUT_tracker` = 4 px, `OUT_tracker→OUT_status` = 4 px, `OUT_status→OUT_dmareq_valid` = 7 px | Giãn cột OUTPUT: nới chiều cao 4 hộp trên lên lần lượt ≈120/120/110/95 px và dời `OUT_dec`…`OUT_dmareq_valid` xuống, giữ khe hở ≥12 px (còn dư chỗ: đáy sơ đồ hiện y=1020 / pageHeight=1060, có thể mở rộng pageHeight hoặc nới bề rộng cột lên 320 px vì mép phải x=1680 < 1700) |
| M4 | Minor | doc-consistency | Chú giải `lg_lb_trk`, `lg_lb_fsm` | Sau lần sửa 1, `OUT_tracker` còn nhận `io_deq_valid` và `cmd_rs2[38:32]`, `OUT_fsm` còn nhận `cmd_rs2[53:48]` và `cmd_rs2[38:32]`, nhưng chú giải vẫn là "Xanh lá … đích của rob_id_bits[5:0] và cmd_rs2[53:48]" và "Cam … đích của io_deq_valid". Chú giải hẹp hơn nội dung hộp | Cập nhật: `lg_lb_trk` → "đích của io_deq_valid (sv:503), rob_id_bits[5:0] (sv:505), cmd_rs2[53:48] và cmd_rs2[38:32] (sv:506)"; `lg_lb_fsm` → "đích của io_deq_valid, cmd_rs2[53:48] và cmd_rs2[38:32]" |
| M5 | Minor | rtl-fact | `OUT_cfg` + nhãn `E_cfg` | Thiếu một đường Khối 6 → Khối 2: điều kiện chốt 12 thanh ghi cấu hình đều có `_cmd_q_io_deq_valid` trong biểu thức enable (sv:309, 315, 321, 326), không chỉ dữ liệu `cmd_rs1`/`cmd_rs2`. Hình chỉ vẽ dải dữ liệu | Bổ sung vào `OUT_cfg`: "`_cmd_q_io_deq_valid` tham gia điều kiện ghi `~(\|control_state) & _cmd_q_io_deq_valid & DoConfig` (sv:309, 315, 321, 326)" và ghi `io_deq_valid` vào nhãn `E_cfg` (hoặc thêm cạnh từ `P_hs`) |
| M6 | Minor | rtl-fact | `OUT_fsm` | Liệt kê chưa đủ đích của `cmd_rs2[53:48]` trong Khối 3: ngoài `row_counter` (sv:318), dải bit này còn vào `_GEN_15` (sv:265) — điều kiện thoát `control_state == 2'h2` (sv:302-303) và cũng là một thành phần của `io_deq_ready` (sv:446) | Thêm dòng: "`cmd_rs2[53:48]` → `_GEN_15` (sv:265) → điều kiện thoát `control_state == 2'h2` (sv:302-303) và `io_deq_ready` (sv:446)" |
| M7 | Minor | style | `IN_fsm`, `N_cov` | Vi phạm quy ước 9 (cấm khẩu ngữ/ẩn dụ đời thường): `IN_fsm` viết "chỉ pop khi lệnh CONFIG được **nuốt ngay**"; `N_cov` viết "**không trông cậy vào** code coverage của RAM" | Thay bằng văn phong kỹ thuật: "chỉ lấy phần tử ra khi lệnh CONFIG được tiêu thụ ngay trong chu kỳ đó"; "không dựa vào code coverage của RAM" |

Không phát hiện finding mới ở mức **Critical** hay **Major**.

## Kiểm tra chồng lấn hộp

Đã so sánh mxGeometry (x, y, width, height) của **toàn bộ 44 vertex** theo từng cặp (946 cặp): **không có cặp nào chồng lấn hình học** (giao diện tích = 0 với mọi cặp). Mép phải lớn nhất x = 1680 < pageWidth 1700; mép dưới lớn nhất y = 1020 < pageHeight 1060.

Các cặp có khe hở dọc nhỏ nhất (không chồng lấn nhưng sát, liên quan finding M3):

| Cặp hộp | Mép dưới hộp trên | Mép trên hộp dưới | Khe hở |
|---|---|---|---|
| `OUT_dmagen` → `OUT_tracker` | 558 | 562 | 4 px |
| `OUT_tracker` → `OUT_status` | 644 | 648 | 4 px |
| `OUT_cfg` → `OUT_dmagen` | 472 | 478 | 6 px |
| `OUT_busy` → `OUT_fsm` | 246 | 252 | 6 px |
| `OUT_fsm` → `OUT_dec` | 324 | 330 | 6 px |
| `OUT_status` → `OUT_dmareq_valid` (hộp mới) | 745 | 752 | 7 px |
| `N_unused` / `N_cov` / `N_nobypass` → `lg_title` | 745 | 765 | 20 px |

Hộp mới `OUT_dmareq_valid` (1410, 752, 270×80) nằm hoàn toàn ngoài vùng của mọi hộp cũ và ngoài vùng chú giải (`lg_lb_inq` rộng nhất kết thúc tại x = 1396 < 1410, y = 838-860 nằm dưới y = 832). Hành lang dọc x = 1098 của cạnh `E_dmareqvalid` nằm gọn giữa `P_ram` (hết x = 1080) và `P_unpack` (bắt đầu x = 1120), đoạn dọc y = 452→764 không cắt qua hộp nào và không trùng đoạn dọc của `E_ready` (x = 1090, y = 154-324), `E_busy` (x = 1100, y = 218-358), `E_deqvalid` (x = 1110, y = 276-392).

## Rà soát toàn diện lần cuối (A-E)

- **A. Kỹ thuật so với RTL:** đối chiếu lại toàn bộ số liệu trên hình — 3 thanh ghi 1 bit (sv:171-173), `ptr_match`/`empty`/`full`/`do_enq`/`do_deq` (sv:174-178), nhánh reset và cập nhật con trỏ (sv:180-191), nối `ram_ext` (`R0_addr=wrap_1`, `R0_en=1'h1`, `W0_addr=wrap`, `W0_en=do_enq`, `W0_data` 51 trường, sv:215-222), ghi đồng bộ `posedge W0_clk` (ram_2x274.sv:15-18) và đọc tổ hợp `R0_data = R0_en ? Memory[R0_addr] : 274'bx` (ram_2x274.sv:33), `Memory[0:1]` 2×274 bit (ram_2x274.sv:14), **51 dải bit giải nén sv:226-276 đúng từng bit** ([6:0], [11:7], [16:12], [17], [18], [19], [24:20], [31:25], [95:32], [159:96], [264:160], [265], [271:266], [272], [273]), 10 cổng deq `/* unused */` (sv:449-455, 495, 497, 498), `io_deq_ready` (sv:446), 12 thanh ghi cấu hình (sv:310-330), 37 trường status pass-through (sv:458-494), `io_busy` (sv:528). Tất cả khớp. Các thiếu sót còn lại chỉ ở mức Minor: M1, M2, M5, M6.
- **B. Màu khối:** 44/44 vertex đúng bảng màu bất biến — vàng `#fff2cc/#d6b656` cho `IN_cmd`/`IN_clk`; cam `#ffe6cc/#d79b00` cho `IN_fsm`/`OUT_fsm`; xanh dương `#dae8fc/#6c8ebf` cho 6 hộp xử lý + 3 ghi chú nét đứt + `OUT_ready` + `OUT_status`; `OUT_dec` `#b1ddf0/#10739e`; `OUT_cfg` `#cdeb8b/#36393d`; `OUT_dmagen` `#e1d5e7/#9673a6`; `OUT_tracker` `#d5e8d4/#82b366`; xám `#bac8d3/#23445d` cho `OUT_busy` và hộp mới `OUT_dmareq_valid` (đúng: sv:229 có 4 khối đóng góp). 8 ô màu chú giải khớp bảng chuẩn.
- **C. Màu bus:** 21/21 cạnh có `strokeColor` = màu khối nguồn (3 cạnh từ hộp vàng `#d6b656`, 1 cạnh từ hộp cam `#d79b00`, 17 cạnh nguồn Khối 6 `#6c8ebf`, gồm cả 2 cạnh mới `E_dmareqvalid` và `E_fsmcnt`). Nhãn nhánh hình thoi: Đúng `#2d7600`, Sai `#a50e0e` — đúng quy ước 5.
- **D. Toàn vẹn XML & nhãn:** `cells: 67 · dup: [] · missing: []`; 21/21 cạnh có `source=`/`target=` trỏ id có thật; 0 cell có nhãn mà thiếu `fontFamily=Helvetica`; nhãn cạnh ghi đúng tên tín hiệu RTL kèm độ rộng bit. Vấn đề còn lại: M2 (nguồn cạnh chưa khớp tín hiệu), M3 (tràn chữ), M4 (chú giải chưa đồng bộ), M7 (văn phong).
- **E. Vi phạm ".scala":** `grep -c scala sodokhoi_6_input_queue.drawio` = **0**.

## Kết luận

**Sạch ở mức phát hành: 0 Critical + 0 Major.** Toàn bộ 7 finding lần 1 (1 Critical, 3 Major, 3 Minor) đã được xử lý đúng và tự kiểm chứng lại được từ RTL; lần sửa 1 không gây chồng lấn hình học, không làm sai màu khối/màu bus, không phá vỡ XML, không đưa chuỗi ".scala" vào file.

Còn **7 finding Minor** (M1-M7): 2 nit sinh ra trực tiếp từ lần sửa 1 (M1 vị trí trích dẫn bit [29], M2 nhãn `io_deq_valid` gắn sai hộp nguồn), 1 rủi ro trình bày do các hộp bị nới chữ mà không nới đủ chiều cao (M3), 1 chú giải chưa đồng bộ với hộp (M4), 2 thiếu sót tồn tại từ trước (M5, M6) và 1 lỗi văn phong tồn tại từ trước (M7). Khuyến nghị xử lý M2 và M3 trước khi chèn hình vào tài liệu vì cả hai ảnh hưởng trực tiếp tới khả năng đọc hiểu của sơ đồ.
