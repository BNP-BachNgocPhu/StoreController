# Tái kiểm lần 2: sodokhoi_3_control_fsm.drawio

**Ngày kiểm:** 2026-08-04
**RTL đối chiếu:** `/data/phubn/chipyard/document/StoreController/StoreController.sv` — đã đọc trực tiếp sv:110-181 (danh sách cổng: sv:119 `io_dma_req_ready`, sv:120 `io_dma_req_valid`, sv:170-171 `pool_en`/`store_en`, sv:177-180 bốn cổng counter-event), sv:183-190 (wire `_cmd_q_io_deq_*`, `_cmd_tracker_io_alloc_ready`, reg `control_state[1:0]`), sv:191-209 (12 thanh ghi cấu hình, 6 bộ đếm, `mvout_1d_enabled`), sv:220-238 (`DoConfig`, `mvout_1d_rows`, `io_counter_event_signal_11_0`, `_io_dma_req_valid_T_6`, `io_dma_req_valid_0`, `_GEN_10`, `_last_row_T_26`, `cmd_tracker_io_alloc_valid`, `_last_row_T_30`), sv:263-273 (`_GEN_13/14/15`, `last_row_1`, `_row_counter_max_T_1`), sv:274-351 (khối `always @(posedge clock)`: reset sv:275-295, chuyển trạng thái sv:297-308, ghi cấu hình sv:309-331, cập nhật bộ đếm sv:317-319 và sv:332-349), sv:440-499 (instance `cmd_q`, `io_deq_ready` sv:446), sv:500-533 (instance `cmd_tracker` và toàn bộ assign đầu ra, gồm sv:513-514, 520, 524-527, 529-532).

Đây là bản kiểm ĐỘC LẬP: mọi kết luận dưới đây được dựng lại từ RTL và từ nội dung `.drawio` hiện tại, không kế thừa kết luận của người sửa.

## Trạng thái các finding lần 1

| # lần 1 | Mức | Đã xử lý đúng? | Ghi chú |
|---|---|---|---|
| 1 | Critical | **ĐÚNG** | Đã có hộp `OUT_cfg` (x=1160, y=730, 500x150) tô `#cdeb8b`/`#36393d` (màu Khối 2 = khối đích, đúng quy ước 2) và cạnh `E_tab_cfg` `P_TAB → OUT_cfg` với `strokeColor=#d79b00` (màu Khối 3 = khối nguồn, đúng quy ước 4), nhãn `control_state[1:0] (điều kiện cho phép ghi cấu hình)`. Xác minh RTL: sv:309, 315, 321, 326 đều mở đầu bằng `~(\|control_state) & _cmd_q_io_deq_valid & DoConfig`, chi phối đúng 12 thanh ghi (4 ở sv:310-313, 1 ở sv:316, 3 ở sv:322-324, 4 ở sv:327-330). Legend `lg_lb_cfg` đã bổ sung chiều nhận. Còn một khiếm khuyết nhỏ về trích dẫn/điều kiện — xem finding mới #6. |
| 2 | Critical | **ĐÚNG** | Nhãn `IN_q` nay ghi "io_deq_bits_cmd_rs2[53:48] — số hàng (rows) của lệnh mvout; giá trị biên đếm = rs2[53:48]-1, wire `_row_counter_max_T_1[5:0]` (sv:269)". Khớp sv:269 `wire [5:0] _row_counter_max_T_1 = _cmd_q_io_deq_bits_cmd_rs2[53:48] - 6'h1;` — trường bit là `rows`, phép trừ 1 nằm ngoài, độ rộng [5:0] đúng. Hết mâu thuẫn với `P_END` và `P_CNT`. |
| 3 | Major | **ĐÚNG** | `OUT_cnt` đã chuyển sang `#ffe6cc`/`#d79b00`. Xác minh RTL: sv:529 `io_counter_event_signal_11 = io_counter_event_signal_11_0` với sv:227 `= control_state == 2'h1`; sv:530 `io_counter_event_signal_12 = _io_dma_req_valid_T_6 \| (&control_state)` với sv:228 `= control_state == 2'h2`. Cả hai thuần `control_state` → đúng một khối lái → tô màu Khối 3 là đúng quy ước 2. Chú thích về signal_13 (sv:531 `\|pool_stride`) và signal_14 (sv:532 `io_dma_req_valid_0 & ~io_dma_req_ready`) là cổng riêng — đúng. Swatch xám đã bỏ, thay bằng ghi chú `lg_lb_nogrey`; `lg_lb_fsm` đã cập nhật. Không còn tham chiếu treo tới id `lg_sw_grey`/`lg_lb_grey`. |
| 4 | Minor | **ĐÚNG** | `S_TAB` mục 2'b10 đã bổ sung "riêng chế độ 1D (mvout_1d_enabled) còn tăng thêm pocol_counter[7:0]/porow_counter[7:0] (sv:340-343)" — khớp sv:340-343 (nhánh `else` của `if (\|pool_stride)` dưới `if (_last_row_T_30)`). |
| 5 | Minor | **ĐÚNG** | `P_TAB` nay ghi "(khối always @(posedge clock) sv:274; đoạn chuyển trạng thái sv:297-308)". sv:274 đúng là dòng `always @(posedge clock)`; sv:297-308 đúng là đoạn gán `control_state`. |
| 6 | Minor | **ĐÚNG** | `subtitle` đã có dòng quy ước "io_deq_valid / io_deq_bits_cmd_* / funct / rs1 / rs2 … tương ứng wire netlist `_cmd_q_io_deq_*` (sv:185-189)". Đối chiếu sv:185-189: đúng 5 wire (valid, funct, rs1, rs2, rob_id_bits). |
| 7 | Minor | **ĐÚNG** | Nhãn `E_cnt_end` nay ghi đủ `row_counter[11:0], block_counter[7:0], porow_counter[7:0], pocol_counter[7:0], wrow_counter[1:0], wcol_counter[1:0]` — khớp sv:194-195, 205-208. |
| 8 | Minor | **ĐÚNG** | `OUT_dma` nay ghi "control_state[1:0] + 6 bộ đếm (kiểm tra khác 0) → io_dma_req_valid (sv:229, 513)" — khớp sv:229 (`(\|{block_counter, row_counter})`, `(\|{wcol_counter, wrow_counter, pocol_counter, porow_counter})`). |
| 9 | Minor | **ĐÚNG về vị trí, nhưng SINH LỖI MỚI** | `S_TAB` đã dời sang (350, 620, 260x290), nằm dưới cột KHỐI XỬ LÝ (`hdr_proc` phủ x=350-1110) và có ghi chú "bảng tra thuộc KHỐI XỬ LÝ, không phải đường tín hiệu vào". Tuy nhiên vị trí mới chắn ngang tuyến của cạnh `E_cfg_CNT` — xem finding mới #1. |

**Không có finding lần 1 nào bị xử lý sai hoặc bỏ sót.** Toàn bộ nội dung kỹ thuật còn lại (P_TAB sv:297-308, P_END sv:265-266, P_CNT sv:317-319/334-337/340-343/346-349, P_FIRE sv:238, OUT_q sv:446, OUT_trk sv:237, độ rộng bit) được kiểm lại lần nữa và vẫn khớp RTL từng biểu thức.

## Finding MỚI (6)

| # | Mức | Loại | Phần tử | Vấn đề | Cách sửa đúng |
|---|---|---|---|---|---|
| 1 | Major | layout-routing | Cạnh `E_cfg_CNT` × hộp `S_TAB` | Đoạn nằm ngang cuối của `E_cfg_CNT` chạy tại y=694 từ x=336 tới điểm vào `P_CNT` (650, 694) — cắt XUYÊN QUA hộp `S_TAB` (x 350-610, y 620-910). Lỗi do lần sửa #9 dời `S_TAB` vào đúng hành lang tuyến này. Đường màu Khối 2 xuyên qua một hộp Khối 3 dễ bị đọc nhầm thành tín hiệu vào `S_TAB`. | Dùng hành lang trống y=600-620 (giữa `P_FIRE` và `S_TAB`): đổi waypoint `E_cfg_CNT` thành (336,517) → (336,610) → (636,610), giữ điểm vào `P_CNT` (0, 0.1). Hoặc hạ `S_TAB` xuống y=720 (cao 190) để nằm hoàn toàn dưới đoạn y=694. |
| 2 | Major | layout-routing | Cạnh `E_cfg_END` × hộp `P_FIRE` | Đoạn nằm ngang đầu của `E_cfg_END` chạy tại y≈491 từ x=310 tới waypoint (626,491) — cắt XUYÊN QUA `P_FIRE` (x 350-600, y 470-600). Lỗi do lần sửa dịch `IN_cfg` từ y=378 xuống y=408: điểm ra `exitY=0.7` chuyển từ y≈461 (trên nóc `P_FIRE`) xuống y≈491 (trong lòng `P_FIRE`). Nguy cơ đọc nhầm `pool_size/pool_porows/pool_pocols/mvout_1d_enabled` là đầu vào của khối tính `io_dma_req.fire`. | Nâng đoạn ngang lên trên nóc `P_FIRE`: đặt `exitY=0.45` cho `IN_cfg` (y≈461) và waypoint (632,461), rồi xuống điểm vào `P_END` (0, 0.3). Lưu ý tránh trùng lane x≈625 của `E_fire_TAB`. |
| 3 | Major | layout-routing | Cạnh `E_q_END` × hộp `P_FIRE` | Đoạn (336,484) → (636,484) do waypoint chỉ định tường minh cắt XUYÊN QUA `P_FIRE` (x 350-600, y 470-600). Đường màu Khối 6 xuyên hộp Khối 3, dễ đọc nhầm `rs2[53:48]/rs2[38:32]` là đầu vào của `P_FIRE`. (Có thể đã tồn tại trước lần sửa nhưng vẫn hiện hữu và waypoint đã được chỉnh trong lần này, nên phải xử lý.) | Đưa đoạn ngang lên trên `P_FIRE` rồi đi xuống trong hành lang x=600-650: waypoint (336,294) → (336,455) → (616,455) → (616,484), giữ điểm vào `P_END` (0, 0.08). |
| 4 | Minor | layout-routing | Cạnh `E_trk_D1` và `E_D1_trk` | Hai cạnh dùng chung điểm neo đáy `D1` (0.5,1) = (475,320): `E_trk_D1` đi (310,367) → (475,367) → (475,320), còn `E_D1_trk` đi (475,320) → (475,460). Hai mũi tên khác màu (#82b366 và #d79b00) chồng lên nhau trên đoạn x=475, y=320-367; độ dài chồng tăng từ ~17 px lên 47 px sau khi `IN_trk` bị dịch xuống 30 px. | Tách neo: đổi `entryX` của `E_trk_D1` thành 0.25 (hoặc `exitX` của `E_D1_trk` thành 0.75) để hai đường không dùng chung cạnh đáy `D1`. |
| 5 | Minor | layout-routing | Cạnh `E_cfg_TAB` × nóc `P_FIRE` | Điểm ra `IN_cfg` (`exitY=0.5`) nay ở y=467, chỉ cách nóc `P_FIRE` (y=470) 3 px; đoạn ngang y=467 chạy từ x=310 tới lane tự động x≈480 sẽ bám sát viền trên `P_FIRE`, nhìn như tiếp xúc. Trước khi dịch `IN_cfg`, khoảng hở là 33 px. | Đổi `exitY` của `E_cfg_TAB` về 0.35 (y≈449) hoặc thêm waypoint ở y=449 để giữ khoảng hở ≥ 15 px với `P_FIRE`. |
| 6 | Minor | rtl-fact | Hộp `OUT_cfg` (mới thêm) | Bốn gạch đầu dòng chỉ trích dẫn dòng ĐIỀU KIỆN (sv:309, 315, 321, 326) trong khi các lệnh gán thanh ghi nằm ở sv:310-313, 316, 322-324, 327-330. Ngoài ra hộp chỉ nêu `control_state==2'b00` mà không nêu hai vế còn lại của điều kiện chung `& _cmd_q_io_deq_valid & DoConfig`, cũng như ba vế phụ riêng của từng nhóm: `_cmd_q_io_deq_bits_cmd_rs2[63:32] != 32'hFFFFFFFF` (sv:315), `\|{rs1[5:4], rs1[7:6]}` (sv:321), `\|rs1[5:4]` (sv:326). Câu "Ở trạng thái khác 2'b00, mọi thanh ghi cấu hình giữ nguyên giá trị" là ĐÚNG, nên đây là thiếu chứ không sai. | Sửa trích dẫn thành sv:309-313, sv:315-316, sv:321-324, sv:326-330 và thêm một dòng: "điều kiện đầy đủ = `~(\|control_state) & io_deq_valid & DoConfig` (+ vế phụ riêng của từng nhóm); Khối 3 đóng góp vế `~(\|control_state)`". |

## Kiểm tra chồng lấn hộp

Đã so sánh mxGeometry của **toàn bộ 39 vertex** theo từng cặp (741 cặp): **không có cặp nào chồng lấn**. Các khoảng hở tới hạn:

| Cặp gần nhất | Khoảng hở |
|---|---|
| `P_FIRE` (y kết thúc 600) ↔ `S_TAB` (y bắt đầu 620) | 20 px theo trục y |
| `S_TAB` (x kết thúc 610) ↔ `P_CNT` (x bắt đầu 650) | 40 px theo trục x |
| `S_TAB` (y kết thúc 910) ↔ `lg_title` (y bắt đầu 930) | 20 px theo trục y |
| `OUT_cnt` (y kết thúc 710) ↔ `OUT_cfg` (y bắt đầu 730) | 20 px theo trục y |
| `IN_cfg` (y kết thúc 526) ↔ `IN_dma` (y bắt đầu 538) | 12 px theo trục y |
| `lg_lb_port` (y kết thúc 1030) ↔ `lg_lb_nogrey` (y bắt đầu 1034) | 4 px theo trục y |

Ghi chú: hộp mới `OUT_cfg` (x 1160-1660, y 730-880) nằm gọn trong trang (1700x1140) và không đụng cụm chú giải (y ≥ 930).

Tuy KHÔNG có chồng lấn hộp–hộp, phép kiểm tuyến cạnh phát hiện **3 trường hợp cạnh cắt xuyên hộp** (finding mới #1, #2, #3) và 2 trường hợp bám sát/chồng đường (finding mới #4, #5).

## Kiểm tra bắt buộc (chạy lại độc lập)

```
cells: 64 dup: [] missing: []
no-helvetica: []      (39 vertex + 23 edge; mọi cell có chữ đều có fontFamily=Helvetica)
grep -c scala sodokhoi_3_control_fsm.drawio  ->  0
```

Bảy cell swatch màu (`lg_sw_*`) không có `fontFamily` nhưng cũng không mang chữ — giữ nguyên như bản gốc, không tính là finding.

## Rà toàn diện 5 nhóm

- **(A) Kỹ thuật vs RTL — ĐẠT** (trừ finding mới #6, mức Minor). Kiểm lại từng biểu thức: `DoConfig` sv:225, `D1` (dạng phủ định sv:305), `P_TAB` sv:298-300/302-303/305-308 kể cả đường tắt IDLE→2'b10/2'b11 và mã `{1'h1, \|pool_stride}`, reset sv:276; `P_END` `_GEN_15` sv:265 và `last_row_1` sv:266 (đủ hai vế, `_GEN_10` sv:233-234, `mvout_1d_rows` sv:226, `_last_row_T_26` sv:236); `P_CNT` đủ 6 bộ đếm với điều kiện/biên/số dòng sv:317-319, 334-337, 340-343, 346-349 và ghi chú "điều kiện cập nhật KHÔNG chứa control_state" (đúng: sv:317, 332, 346, 348 chỉ dùng `_last_row_T_30` và `pool_stride`); `OUT_q` bốn nhánh sv:446; `OUT_trk` sv:237; `OUT_dma` sv:229, 513-514, 520, 524-527; `OUT_cnt` sv:227-228, 529-532. Độ rộng bit khớp sv:190, 194-208. Không có tín hiệu bịa; bốn tên IDLE/WAIT_FIRST_BEAT/SWEEP_LINEAR/SWEEP_POOL vẫn được khai báo rõ là quy ước tài liệu.
- **(B) Màu khối — ĐẠT.** `IN_dec` #b1ddf0/#10739e, `IN_q` #dae8fc/#6c8ebf, `IN_trk` #d5e8d4/#82b366, `IN_cfg` #cdeb8b/#36393d, `IN_dma` #e1d5e7/#9673a6, `IN_port` #fff2cc/#d6b656; `D1`/`P_FIRE`/`P_TAB`/`P_END`/`P_CNT`/`S_TAB`/`hdr_proc` #ffe6cc/#d79b00; `OUT_q`, `OUT_trk`, `OUT_dma` tô màu khối đích; `OUT_cnt` #ffe6cc/#d79b00 (1 khối lái); `OUT_cfg` #cdeb8b/#36393d. Không còn màu xám #bac8d3 trên trang này và ghi chú `lg_lb_nogrey` giải thích đúng lý do.
- **(C) Màu bus — ĐẠT 23/23 cạnh.** #10739e (từ `IN_dec`), #6c8ebf (từ `IN_q`), #82b366 (từ `IN_trk`), #36393d (3 cạnh từ `IN_cfg`), #9673a6 (từ `IN_dma`), #d6b656 (từ `IN_port`), #d79b00 (14 cạnh nội bộ Khối 3, gồm cạnh mới `E_tab_cfg`). Nhãn nhánh Đúng `E_D1_TAB_T` fontColor=#2d7600, nhánh Sai `E_D1_TAB_F` fontColor=#a50e0e — đúng quy ước 5.
- **(D) Toàn vẹn XML & nhãn — ĐẠT** về XML (64 cell, 0 trùng id, 23/23 cạnh có source/target hợp lệ, Helvetica đầy đủ). **KHÔNG ĐẠT về bố trí tuyến cạnh** (finding mới #1-#5).
- **(E) Vi phạm ".scala" — ĐẠT,** 0 lần xuất hiện.

## Kết luận

**Còn 0 Critical + 3 Major** (đều thuộc loại tuyến cạnh cắt xuyên hộp, phát sinh/bộc lộ sau lần sửa 1) **+ 3 Minor**.

Toàn bộ 9 finding lần 1 đã được xử lý đúng và có căn cứ RTL; nội dung kỹ thuật của bản vẽ hiện đã khớp RTL ở mức từng biểu thức. Tuy nhiên thao tác dịch bố cục kèm theo (dời `S_TAB` vào cột KHỐI XỬ LÝ, dịch bốn hộp INPUT xuống 30 px) đã đẩy ba tuyến tín hiệu `E_cfg_CNT`, `E_cfg_END`, `E_q_END` đi xuyên qua `S_TAB`/`P_FIRE`. Đây là lỗi biểu diễn có nguy cơ gây hiểu sai liên kết, cần sửa trước khi chốt bản vẽ; cách sửa đề xuất chỉ động vào waypoint/điểm neo, không đụng nội dung kỹ thuật.

Mục còn treo từ lần 1 (ngoài phạm vi tệp này): `sodokhoi_4_dma_request_gen.drawio`, hộp `OUT_evt` với `io_counter_event_signal_14` (sv:532 — chỉ do Khối 4 lái) vẫn cần rà lại quy tắc tô màu cho thống nhất.
