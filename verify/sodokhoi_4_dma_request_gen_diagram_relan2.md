# Tái kiểm lần 2: sodokhoi_4_dma_request_gen.drawio

**Ngày kiểm:** 2026-08-04
**RTL đối chiếu:**
- `/data/phubn/chipyard/document/StoreController/StoreController.sv` — đọc sv:115-180 (toàn bộ khai báo cổng `io_dma_req_*`, `io_counter_event_signal_*`), sv:180-280 (wire tổ hợp + khối `ifndef SYNTHESIS`), sv:455-462 và sv:490-534 (instance `cmd_q`, `cmd_tracker`, toàn bộ `assign io_dma_req_bits_*`).
- Trọng tâm theo yêu cầu: sv:209-238, sv:240-262 (A1/A2), sv:506, sv:513-527, sv:532.
- File `.drawio` đọc đủ 321 dòng; ngoài ra dùng script XML để (a) đối chiếu màu 39 vertex + 30 edge với bảng màu chuẩn, (b) dựng lại polyline trực giao của từng edge từ `exitX/exitY` + `Array/mxPoint` + `entryX/entryY` rồi kiểm giao với thân mọi hộp (hình thoi kiểm bằng bất đẳng thức |Δx|/a+|Δy|/b<1), (c) tính điểm neo nhãn edge theo trung điểm chiều dài đường đi.

## Trạng thái các finding lần 1

| # lần 1 | Mức | Đã xử lý đúng? | Ghi chú |
|---|---|---|---|
| 1 | Critical | ĐÚNG | `E_fsm_P0` nay chỉ còn `porow/pocol_counter[7:0], wrow/wcol_counter[1:0]`. Tự kiểm chứng lại: mọi biểu thức của `P0` (sv:209, 211-218, 221-222, 224, 226, 231, 233-234) không có toán hạng `block_counter`; `block_counter` chỉ xuất hiện tại sv:229, 520, 524, 525, 527 — đúng phạm vi `P2`/`P3`, và hai cạnh `E_fsm_P2`/`E_fsm_P3` đã mang tín hiệu này. |
| 2 | Critical | ĐÚNG (về kết nối) | Đã có `E_cfg_D1`: `source=IN_cfg`, `target=D1`, nhãn `pool_stride[1:0]`, `fillColor=#cdeb8b`, `strokeColor=#36393d`, `fontFamily=Helvetica`. Khớp sv:230 `_io_dma_req_bits_vaddr_T = (|pool_stride) | mvout_1d_enabled`. Điểm vào `entryX=0.25/entryY=0.25` → toạ độ (382.5, 475), nằm CHÍNH XÁC trên cạnh xiên trên-trái của hình thoi (đoạn (335,520)→(430,430)) — đúng như người sửa khai báo. Nhãn `E_cfg_D1` neo tại (340,405) rộng ≈71 px (kết thúc ≈411), nhãn `E_P0_D1` neo tại (430,405) — cách nhau ≈19 px, chật nhưng KHÔNG đè. |
| 3 | Major | ĐÚNG | `E_P3_note` nay `fillColor=#e1d5e7; strokeColor=#9673a6`, vẫn giữ `dashed=1;dashPattern=8 4`. Khối nguồn `P3` thuộc Khối 4 ⇒ đúng quy tắc bus. |
| 4 | Minor | ĐÚNG (phương án a) | `OUT_evt` giữ `#bac8d3/#23445d`, h=105, đã bổ sung giải thích signal_11/12 (sv:529-530, Khối 3), signal_13 (sv:531, Khối 2), signal_14 (sv:532, Khối 4). Đối chiếu RTL: đúng cả 4 nguồn. |
| 5 | Minor | ĐÚNG | `blocks[6:0]` (sv:222 `wire [6:0] _blocks_T_3`), `blocks-1[7:0]` (sv:234 `wire [7:0] _GEN_10`), `orow[10:0]`/`ocol[10:0]` (sv:214/218 `wire [10:0]`), `mvout_1d_rows[15:0]` (sv:226) — đã ghi đủ trong hộp `P0` và trong nhãn `E_P0_P2`, `E_P0_P3`. |
| 6 | Minor | ĐÚNG | `lg_lb_ext` = "cổng VÀO ngoài module — io_dma_req_ready"; dòng 3 của `lg_note` giải thích cổng RA (io_dma_req tím Khối 4, status xanh dương Khối 6, counter event xám). |
| 7 | Minor | **CHƯA ĐÚNG** | Lý do bác bỏ `y=760` là chính xác (`P3` chiếm y 590-780). Nhưng hành lang thay thế `y=830` lại đụng chỗ khác: xem finding MỚI #1. Việc dịch 17 ô chú giải xuống +90 px và `pageHeight`→1140 thì đúng và không sinh chồng lấn hộp. |

## Finding MỚI (6)

| # | Mức | Loại | Phần tử | Vấn đề | Cách sửa đúng |
|---|---|---|---|---|---|
| 1 | **Major** | hình học (DO LẦN SỬA GÂY RA) | `E_q_status` (hành lang mới `y=830`) | Hành lang `y=830` trùng khu vực đã có `E_P3_note`: đường đi thực của `E_P3_note` là (939,780)→(943,828)→(1030,828), tức đoạn NGANG `y≈828` từ x=939 đến 1030 chạy **song song cách đoạn ngang `y=830` của `E_q_status` chỉ 2 px** trên đoạn x 939-1010 — hai nét đứt sẽ dính thành một nét dày. Nặng hơn: nhãn `E_q_status` (88 ký tự, fontSize=11, fontStyle=1, `align=left`, `labelBackgroundColor=#FFFFFF`) neo tại (716,830) nên trải từ x≈716 đến x≈1250, **đè trắng lên hộp `NOTE_assert` (x 1030-1590, y 790-940) khoảng 220 px** và chồng lên chính nhãn của `E_P3_note` (neo (961,828)). Tức lỗi "nhãn đè chú giải" của finding 7 không được xử lý mà chỉ dời sang đè hộp ghi chú. | Hai bước: (a) đổi hành lang sang dải trống `y=860` (dưới `E_P3_note` y≈828, trên `lg_title` y=890): waypoint `(320,608)→(320,860)→(1010,860)→(1010,495)`; (b) neo nhãn về phía nguồn để nó nằm trong khoảng trống x 330-990 — thêm `<mxGeometry x="-0.55" relative="1" as="geometry">` cho `E_q_status` (hoặc cắt nhãn thành 2 dòng bằng `<br>` để bề rộng còn ≈290 px). |
| 2 | Major | hình học (tồn tại từ trước, lần 1 bỏ sót) | `E_cfg_P1`, `E_cfg_P2`, `E_cfg_P3` | Ba đoạn ngang xuất phát từ `IN_cfg` chạy thẳng **xuyên qua thân hộp `P0`** (P0: x 330-530, y 130-380): `E_cfg_P1` tại y≈204 (dài 200 px trong hộp), `E_cfg_P2` tại y≈288 (200 px), `E_cfg_P3` tại y≈335 (199 px). Ba bus lime sẽ gạch ngang phần chữ của `P0`. | Dồn ba cạnh này xuống hành lang trống giữa `P0` và `D1` (`y` 385-425) trước khi sang phải: ví dụ `E_cfg_P1` = `(315,204)→(315,392)→(556,392)→(556,156)`; tương tự `E_cfg_P2` dùng y=400, `E_cfg_P3` dùng y=408 (mỗi cạnh một mức y để không trùng nhau). |
| 3 | Major | hình học (tồn tại từ trước) | `E_fsm_P2`, `E_fsm_P3`, `E_q_P0`, `E_q_P1`, `E_q_P2`, `E_q_P3` | Sáu cạnh cắt xuyên **thân hình thoi `D1`** (tâm (430,520), nửa trục 95×90): `E_fsm_P2` y≈444 (30 px), `E_fsm_P3` y≈477 (99 px), `E_q_P0` — đoạn ngang y=511 (56 px) và đoạn đứng x=400 từ y=511 lên 380 (53 px) đi xuyên góc trên-trái, `E_q_P1` y≈539 (150 px), `E_q_P2` y≈560 (106 px), `E_q_P3` y≈594 (34 px). Riêng `E_q_P0` còn tạo hiểu nhầm là `rs2[38:32]` nối vào `D1`. | Dời điểm gấp đứng của cả 6 cạnh sang hành lang trái `x` 300-325 (giữa cột INPUT kết thúc x=290 và `P0/D1` bắt đầu x≈330), đi dọc tới dải trống `y` 615-630 (dưới `D1`, `D1` kết thúc y=610) rồi mới sang phải tới hành lang `x` 530-560. Riêng `E_q_P0` (đích là `P0`) nên đổi sang đi ở `x=318` lên `y≈400` rồi vào `P0` bằng `entryX=0/entryY=0.95` thay vì vào từ đáy. |
| 4 | Minor | hình học (tồn tại từ trước) | `E_ext_P3` | Điểm gấp `(672,708)` nằm **bên trong** hộp `P3` (x 570-980, y 590-780): đoạn ngang y=708 chui vào hộp từ x=570 tới 672 (≈102 px) rồi đi tiếp trong lòng hộp xuống điểm vào `entryX=0.25/entryY=1` = (672.5,780) — mũi tên đâm vào cạnh đáy TỪ BÊN TRONG. | Đưa điểm gấp ra ngoài hộp: `(672,800)` và giữ `entryX=0.25/entryY=1`, tức `(290,708)→(672,708)?` đổi thành `(290,708)→(510,708)→(510,800)→(672,800)→(672,780)`; hoặc đơn giản đổi điểm vào thành `entryX=0/entryY=0.95` và bỏ điểm gấp. |
| 5 | Minor | hình học (tồn tại từ trước) | `E_D1_spad`, `E_D1_lin`, `E_D1_P2` | Điểm xuất đặt trên **hộp bao** chứ không trên đường bao hình thoi: `exitX=1,exitY=0.25`→(525,475), `exitX=1,exitY=0.75`→(525,565), `exitX=1,exitY=0.9`→(525,592). Tại các y đó hình thoi chỉ rộng tới x≈477/477/449, nên ba mũi tên bắt đầu lơ lửng cách thân hình thoi 48-76 px. | Dùng điểm nằm trên cạnh xiên: `E_D1_spad` `exitX=0.75/exitY=0.25` (=477.5,475), `E_D1_lin` `exitX=0.75/exitY=0.75` (=477.5,565), `E_D1_P2` `exitX=0.5/exitY=1` (=430,610 — đỉnh dưới). |
| 6 | Minor | hình học (tồn tại từ trước) | `E_P2_OUT` vs `E_P3_OUT` | `E_P3_OUT` ép hành lang đứng `x=1005` (waypoint (1005,619),(1005,397)); `E_P2_OUT` không có điểm gấp nên draw.io tự bẻ tại trung điểm `x=1005` → hai bus tím **trùng khít nhau trên dải y 397-445** (48 px). | Tách hành lang: đặt waypoint `(995,…)` cho `E_P2_OUT` và giữ `x=1005` cho `E_P3_OUT` (lưu ý `x=1010` đã bị `E_q_status` chiếm). |

Ghi chú thêm (không tính là finding): nhãn của `E_P3_note` (neo (961,828), rộng ≈300 px) vốn đã đè lên `NOTE_assert` từ trước; sau khi sửa finding 1 ở trên nên chỉnh luôn bằng `<mxGeometry x="-0.4" relative="1">`. Cạnh `E_D1_P2` là nhánh thứ tư ra khỏi hình thoi nhưng không mang nhãn Đúng/Sai — chấp nhận được vì nó biểu diễn tín hiệu chọn nhánh, không phải kết luận Đúng/Sai.

## Kiểm tra chồng lấn hộp

Quét đủ 741 cặp trong 39 vertex (đã tính cả `title/subtitle/hdr_*/lg_*`): **không có cặp nào chồng lấn**. Các mốc sát nhau nhất: `OUT_evt` kết thúc y=775 ↔ `NOTE_assert` bắt đầu y=790 (hở 15 px); `lg_lb_inq/trk/ext/evt` kết thúc x=1016 ↔ `NOTE_assert` bắt đầu x=1030 (hở 14 px); `lg_note` kết thúc y=1094 ↔ `pageHeight`=1140 (hở 46 px). `maxX=1670 < pageWidth=1700`. Việc tăng `OUT_evt` 70→105 và dịch chú giải +90 px KHÔNG sinh chồng lấn hộp mới.

## Rà soát 5 nhóm

- **(A) Kỹ thuật vs RTL — SẠCH.** Đối chiếu lại toàn bộ: cổng sv:119-132/170-171/180 khớp từng số dòng trong `OUT_dma_main`, `OUT_evt`; 37 trường status sv:133-169 khớp đúng thứ tự và độ rộng với danh sách trong `OUT_dma_status`, nguồn pass-through sv:458-494 (đúng 37 dòng, tên cổng `io_deq_bits_cmd_status_*` chính xác); `P0` (sv:209, 214, 218, 221-222, 224, 226, 231, 233-234), `P1` (sv:514 + `_GEN_7` sv:223), `P2` (sv:515-527, `_GEN_10` sv:234, `_io_dma_req_bits_len_T_5` sv:235, `_last_row_T_26` sv:236), `P3` (sv:229 bốn nhánh, sv:506 ba nhánh `bytes_to_read`, sv:532), `D1` (sv:230, 514), `NOTE_assert` (sv:238, 241, 249-254, 255-260) — không phát hiện sai lệch nào về tên tín hiệu, độ rộng bit, điều kiện hay số dòng.
- **(B) Màu khối — SẠCH.** 39/39 vertex có cặp `fillColor/strokeColor` đúng bảng chuẩn (không cell nào lệch).
- **(C) Màu bus — SẠCH.** 30/30 edge có `strokeColor`/`fillColor` bằng đúng màu khối nguồn (kể cả `E_cfg_D1` mới và `E_P3_note` đã sửa). Nhánh Đúng `#2d7600` (E_D1_spad), nhánh Sai `#a50e0e` (E_D1_pool, E_D1_lin) đúng quy ước.
- **(D) Toàn vẹn XML & nhãn — SẠCH.** `cells: 72  dup: []  missing: []`; mọi cell có `value` đều còn `fontFamily=Helvetica` (danh sách thiếu = rỗng); văn phong tiếng Việt kỹ thuật, không khẩu ngữ.
- **(E) Vi phạm ".scala" — SẠCH.** `grep -c scala` = 0.

## Kết luận

Còn **0 Critical + 3 Major + 3 Minor**.

- 6/7 finding lần 1 được xử lý đúng (1, 2, 3, 4, 5, 6). Riêng finding 7 CHƯA đạt: hành lang `y=830` mới lại trùng đường và nhãn của `E_P3_note`, đồng thời nhãn `E_q_status` đè lên hộp `NOTE_assert` — bản chất lỗi (nhãn/đường đè phần tử khác) chỉ được dời chỗ chứ chưa khử.
- Lần sửa gây ra **1 finding MỚI mức Major** (finding MỚI #1). Các thay đổi còn lại (bỏ `block_counter`, thêm `E_cfg_D1`, đổi màu `E_P3_note`, mở rộng `OUT_evt`, ghi độ rộng bit, sửa chú giải, dịch chú giải + `pageHeight`) đều đúng và không sinh chồng lấn hộp.
- 5 finding còn lại là lỗi hình học tồn tại từ trước mà lần kiểm 1 bỏ sót (9 cạnh cắt xuyên `P0`/`D1`, 1 cạnh đi trong lòng `P3`, 3 điểm xuất lơ lửng ngoài hình thoi, 2 bus trùng hành lang). Nội dung kỹ thuật, màu sắc và tính toàn vẹn XML đã sạch hoàn toàn.
