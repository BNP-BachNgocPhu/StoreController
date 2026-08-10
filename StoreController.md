# StoreController - Module Design Review | VSC-DV-SC | v0.1

**VIETTEL SEMICONDUCTOR CENTER**

# SOVRA

*Design Verification - RTL Module Review*
**StoreController**
Module Design Review Document
*Gemmini Accelerator | RISC-V Chipyard*

| Document No. | Version | Date | Status |
|---|---|---|---|
| SOVRA-DV-SC | 0.1 | 2026-08-04 | DRAFT |

> Số hiệu tài liệu ở trên là **đề xuất** (mirror mẫu `SOVRA-DV-RS` của
> ReservationStation) — chưa được user xác nhận chính thức, xem việc còn mở
> trong `PLAN_StoreController_Doc.md`.

RTL nguồn (source of truth): `StoreController.sv`, `DMACommandTracker_1.sv`,
`Queue2_GemminiCmd.sv`, `ram_2x274.sv` — trích từ build **3C8G**
(`3C8G_32x32_fixedpoint_ndyn_062826`), **md5 khớp byte-for-byte** với bản
trong thư mục tài liệu này (verify 2026-08-04) → **cùng baseline RTL với
ReservationStation.sv**. Mọi tham chiếu RTL trong tài liệu neo theo dòng của
4 file `.sv` này. **Không dùng `.scala`** (quyết định của user 2026-08-04) —
khác quy ước gốc của ReservationStation.md.

---

## 1. System Overview & Operation

### 1.1 Mô tả tổng quan

Vai trò của StoreController trong toàn bộ hệ thống.

- Trong dòng lệnh CONFIG → MVIN → PRELOAD/COMPUTE → **MVOUT** mà Gemmini nhận
  từ CPU/FSM vòng lặp (đã "unroll" bởi LoopConv/LoopMatmul, xem
  `ReservationStation.md` §1.1), **StoreController** là controller thực thi
  đứng sau **ReservationStation** cho **toàn bộ nhánh MVOUT**: nhận lệnh đã
  được cấp phát ở hàng **ST** và issue tới, rút dữ liệu từ **scratchpad** hoặc
  **accumulator**, phát chuỗi yêu cầu **DMA** ghi ra bộ nhớ ngoài, rồi báo
  `io_completed` (`rob_id`) ngược về ReservationStation để thu hồi entry.
- Khác với ReservationStation (một **scoreboard 28-entry không có FSM trung
  tâm**), StoreController **là một FSM điều khiển trung tâm thật sự**: một
  thanh ghi `control_state` 2-bit (`StoreController.sv:190`) tuần tự hoá toàn
  bộ quá trình xử lý **một lệnh MVOUT tại một thời điểm** — không xử lý song
  song nhiều lệnh như ERF của ReservationStation.
- StoreController hỗ trợ **ba chế độ ghi ra**:
  - **Tuyến tính (linear/block-mvout):** quét theo `stride` cấu hình, chia
    thành nhiều "block" (≤32 hàng/block) nếu vùng ghi lớn hơn giới hạn.
  - **Pooling:** giảm mẫu 2D (max/avg theo cấu hình bên ngoài module) trước
    khi ghi ra, quét bằng 4 bộ đếm lồng nhau `porow/pocol/wrow/wcol`.
  - **1D-block (`mvout_1d_enabled`):** một chế độ **tái dùng trường cấu hình
    pooling** để đánh dấu (`pool_size!=0 & pool_stride==0`,
    `StoreController.sv:209`) — đây là một **quirk đặt tên** cần giải thích
    kỹ trong glossary để tránh nhầm là "đang pooling".
- Tiến trình vận hành khách quan của module (mức khái niệm):
```
mỗi khi state==IDLE (00) & cmd_q có lệnh hợp lệ:
  nếu DoConfig (funct==0 & rs1[1:0]==2'b10):
    latch 12 thanh ghi cấu hình (stride/activation/acc_scale/pool_*) từ rs1/rs2
    state giữ nguyên IDLE
  ngược lại (lệnh MVOUT/STORE_SPAD):
    cấp phát 1 slot cmd_tracker (bytes_to_read theo chế độ tuyến tính/1D/pooling)
    nếu io_dma_req (beat đầu) được chấp nhận NGAY chu kỳ này: state ← SWEEP (10/11)
    ngược lại: state ← WAIT_FIRST_BEAT (01)
ở WAIT_FIRST_BEAT: chờ io_dma_req_ready rồi mới chuyển sang SWEEP (10 nếu
  pool_stride==0, 11 nếu khác 0)
ở SWEEP (10 = tuyến tính/1D, 11 = pooling): mỗi beat được chấp nhận, tăng
  counter quét tương ứng; hết vùng quét → state ← IDLE
song song mỗi chu kỳ, không phụ thuộc state:
  mỗi khi io_dma_resp_valid: cmd_tracker.bytes_left -= 1
  khi bytes_left == 0: phát io_completed(rob_id đã lưu)
```
- **Lưu ý (chưa xác minh sâu, cần đưa vào Known Limitations):** điều kiện
  `DoConfig` chỉ khớp chính xác `rs1[1:0]==2'b10` (CONFIG_STORE theo bảng
  funct đã verify ở `ReservationStation.md` §2.1). **CONFIG_NORM**
  (`rs1[1:0]==2'b11`) — cũng được ReservationStation phân vào hàng ST —
  **không** khớp điều kiện này, nên nếu một lệnh CONFIG_NORM thực sự tới được
  StoreController, nó sẽ rơi vào nhánh "MVOUT" (cấp phát `cmd_tracker`, phát
  `io_dma_req`) thay vì chỉ latch cấu hình. Quan sát RTL này khớp với ghi chú
  cũ trong dự án về quirk "CONFIG_NORM bị decode thành store" khi
  `has_normalizations=false` — cần xác nhận lại bằng mô phỏng trước khi kết
  luận đây có phải hành vi cố ý hay không.

### 1.2 Vị trí trong hệ thống

StoreController nằm giữa **ReservationStation** (nguồn lệnh — cổng
`io_issue_st_*` phía ReservationStation tương ứng với cổng `io_cmd_*` phía
StoreController) và **DMA engine** bên ngoài (`io_dma_req`/`io_dma_resp`),
song song đường phản hồi `io_completed` quay ngược về ReservationStation để
thu hồi entry hàng ST — cùng cấp với LoadController và ExecuteController.

`[HÌNH 1 — CHỜ VẼ: StoreController_SystemPlacement.drawio, mirror phong cách
ReservationStation_SystemPlacement.drawio]`

### 1.3 Sub-module Summary

Khác với ReservationStation (**gần như leaf module**, chỉ 1 blackbox
`plusarg_reader` ngoài datapath), StoreController có **phân cấp 2 tầng thật
sự**: hai sub-module con instantiate trực tiếp, và một trong hai lại
instantiate tiếp một sub-module cháu.

*Kiểm chứng trên nguồn / Verified against source:* `StoreController.sv`
instantiate `Queue2_GemminiCmd` (`sv:390`, tên instance `cmd_q`) và
`DMACommandTracker_1` (`sv:500`, tên instance `cmd_tracker`); bên trong
`Queue2_GemminiCmd.sv` lại instantiate `ram_2x274` (RAM leaf).

| Sub-module | Main function | Instance name | Instantiate tại |
|---|---|---|---|
| `Queue2_GemminiCmd` (Decoupled Queue, depth=2, phần tử `GemminiCmd` 274-bit) | Đệm lệnh RoCC đầu vào giữa `io_cmd` và logic điều khiển | `cmd_q` | `StoreController.sv:390` |
| `DMACommandTracker_1` (1 slot) | Theo dõi **1** request DMA đang bay, đếm số phản hồi trả về, báo hoàn tất | `cmd_tracker` | `StoreController.sv:500` |
| `ram_2x274` (RAM leaf, 2×274-bit, ghi đồng bộ/đọc tổ hợp, `// VCS coverage exclude_file`) | Bộ nhớ vật lý chứa tối đa 2 lệnh đang trong `cmd_q` | *(cháu, bên trong `cmd_q`)* | `Queue2_GemminiCmd.sv` |

Các khối **logic nội bộ** (không phải sub-module instantiate mà là
register/wire trực tiếp trong `StoreController`):

| Logic nội bộ | Vai trò | SV ref |
|---|---|---|
| Command Decode/Classify | `dst_is_spad` (SPAD hay accumulator), `DoConfig` (có phải lệnh CONFIG_STORE) | `sv:220`, `sv:225` |
| Config cache | 12 thanh ghi cấu hình: `stride/activation/acc_scale/pool_stride/pool_size/pool_out_dim/pool_porows/pool_pocols/pool_orows/pool_ocols/pool_upad/pool_lpad` | `sv:191-204` |
| FSM điều khiển trung tâm | `control_state` 2-bit, 4 trạng thái (chi tiết §3, chưa viết) | `sv:190` |
| Bộ đếm quét | `row_counter/block_counter` (tuyến tính+1D), `porow_counter/pocol_counter/wrow_counter/wcol_counter` (pooling) | `sv:194-208` |
| Sinh yêu cầu DMA | Tính `vaddr/laddr/len/block/acc_act/acc_scale/pool_en/store_en` cho mỗi beat | `sv:513-527` |
| Bộ đếm hiệu năng | 4 tín hiệu `io_counter_event_signal_11..14` | `sv:529-532` |

`[HÌNH 2 — CHỜ VẼ: StoreController_ArchitectureOverview.drawio, mirror phong
cách ReservationStation_ArchitectureOverview.drawio]`

**Bảng chức năng (tạm thời, dựa trên RTL walkthrough §1.4 — CHƯA đối chiếu
Hình 2 vì diagram chưa vẽ; sẽ verify lại khi có Hình 2, theo đúng kỷ luật đã
áp dụng cho ReservationStation):**

| # | Chức năng | Cơ chế RTL | Cổng I/O liên quan |
|---|---|---|---|
| 1 | Đệm lệnh vào | `cmd_q` (`Queue2_GemminiCmd`, depth 2) | IN `io_cmd_*` |
| 2 | Giải mã & phân loại lệnh | `dst_is_spad`, `DoConfig` | Nội bộ |
| 3 | Nạp & lưu tham số cấu hình | Config cache — latch khi `DoConfig & state==IDLE` | Nội bộ |
| 4 | Cấp phát theo dõi DMA | `cmd_tracker.io_alloc` khi `state==IDLE` & không phải config | Nội bộ ↔ `DMACommandTracker_1` |
| 5 | Điều khiển trình tự quét | `control_state` FSM 4 trạng thái | Nội bộ |
| 6 | Sinh địa chỉ & tham số DMA | `vaddr/laddr/len/block/acc_act/acc_scale/pool_en/store_en` | OUT `io_dma_req_*` |
| 7 | Theo dõi phản hồi & báo hoàn tất | `cmd_tracker` đếm `io_dma_resp_valid`, phát khi đủ | IN `io_dma_resp_valid`; OUT `io_completed_*` |
| 8 | Báo bận | `cmd_q` còn lệnh **hoặc** `cmd_tracker` đang bận | OUT `io_busy` |
| 9 | Bộ đếm hiệu năng | `state==01` / `state∈{10,11}` / `pool_stride!=0` / back-pressure trên `io_dma_req` | OUT `io_counter_event_signal_11..14` |

### 1.4 Nguyên lý hoạt động (step-by-step)

Mục này diễn giải luồng hoạt động **hoàn toàn dựa trên RTL đã đọc trực tiếp**
(chưa có Hình 2 để đối chiếu — sẽ bổ sung tham chiếu hình khi diagram được
vẽ). StoreController vận hành theo **FSM trung tâm `control_state`**, xử lý
tuần tự **một lệnh MVOUT tại một thời điểm** — khác cơ chế song song toàn bảng
của ReservationStation.

**Bước 0 — Reset.** `reset` đưa `control_state` về `2'b00` và toàn bộ 12
thanh ghi cấu hình + 6 bộ đếm quét về 0 (`sv:274-294`). Chưa có lệnh nào đang
xử lý; `io_busy=0` (`cmd_q` rỗng và `cmd_tracker` rảnh).

**Bước 1 — Nhận lệnh & rẽ nhánh (`state==00`, IDLE).**
- `cmd_q` đệm lệnh RoCC vào từ `io_cmd_*`.
- Khi `cmd_q` có lệnh hợp lệ và `state==00`:
  - **CONFIG** (`DoConfig`): latch 12 thanh ghi cấu hình từ `rs1`/`rs2`
    (`sv:309-330`); `state` **giữ nguyên** `00`; lệnh CONFIG dequeue ngay
    trong 1 chu kỳ, không đi qua `01`/`10`/`11`.
  - **MVOUT/STORE_SPAD**: cấp phát 1 slot `cmd_tracker`
    (`cmd_tracker_io_alloc_valid`, `sv:237`) với `bytes_to_read` tính theo chế
    độ đang cấu hình (pooling: `pool_porows×pool_pocols×pool_size²`; 1D:
    `mvout_1d_rows`; tuyến tính: `rows×blocks`, `sv:506`). **Cùng chu kỳ**,
    module đã tính sẵn `io_dma_req` (beat đầu tiên) — nếu `io_dma_req_ready`
    lên 1 **ngay chu kỳ này**, `state` nhảy **thẳng** sang SWEEP (`10` hoặc
    `11`, bỏ qua `01`); nếu chưa, `state ← 01` (`sv:307-308`).

**Bước 2 — Chờ beat đầu tiên (`state==01`, chỉ xảy ra khi Bước 1 KHÔNG nhảy
thẳng).** Giữ nguyên `io_dma_req` cho tới khi `io_dma_req_ready` lên 1; khi
đó `state ← 10` (nếu `pool_stride==0`) hoặc `state ← 11` (nếu khác 0)
(`sv:298-301`).

**Bước 3 — Quét & phát chuỗi DMA request (`state==10` hoặc `11`).**
- `state==10` (tuyến tính/1D): mỗi beat được chấp nhận, `row_counter`/
  `block_counter` tăng theo mode tuyến tính, hoặc `row_counter` mô phỏng chỉ
  số hàng gộp trong `mvout_1d_rows` ở mode 1D (`sv:317-320`); dừng quét khi
  `block==block cuối & row==row cuối` (`sv:265,302-303`) → `state ← 00`.
- `state==11` (pooling): 4 bộ đếm lồng nhau `porow/pocol/wrow/wcol` tăng theo
  thứ tự `wcol → wrow → pocol → porow` mỗi beat (`sv:332-349`); dừng quét khi
  cả 4 bộ đếm chạm giá trị cuối (`last_row_1`, `sv:266`) → `state ← 00`.
- Mỗi beat, `io_dma_req_bits_store_en` đánh dấu request cuối của lệnh — mode
  tuyến tính khi `block==block cuối`; mode pooling khi `wrow==wcol==cuối`
  (`sv:527`).

**Bước 4 — Theo dõi phản hồi & báo hoàn tất (song song, không phụ thuộc
`state`).**
- Mỗi `io_dma_resp_valid`: `cmd_tracker.bytes_left -= 1`
  (`DMACommandTracker_1.sv:106-107`).
- Khi `bytes_left==0`: `cmd_tracker` phát `io_cmd_completed_valid` mang
  `rob_id` đã lưu → `io_completed_*` báo hoàn tất về ReservationStation
  (`DMACommandTracker_1.sv:81,132-133`).
- Vì `cmd_tracker` chỉ có **1 slot**, lệnh MVOUT kế tiếp — dù `state` đã quay
  về `00` — **không thể** được cấp phát theo dõi cho tới khi slot hiện tại
  hoàn tất hết `bytes_left`. Đây là điểm giới hạn thông lượng cần đưa vào
  Known Limitations.

**Bước 5 — Báo bận & bộ đếm hiệu năng (mỗi chu kỳ).**
- `io_busy = (cmd_q còn lệnh) ∨ (cmd_tracker đang bận)` (`sv:528`).
- 4 tín hiệu `io_counter_event_signal_11..14`: `signal_11` = đang ở `state==01`
  (chờ beat đầu); `signal_12` = đang sweep (`state∈{10,11}`); `signal_13` =
  đang ở chế độ pooling (`pool_stride!=0`); `signal_14` = đang bị back-pressure
  trên `io_dma_req` (`valid & ~ready`) (`sv:529-532`).

**Tóm tắt một vòng:** `io_cmd` → `cmd_q` (đệm) → rẽ nhánh **CONFIG** (latch
cấu hình, ở lại IDLE) hoặc **MVOUT** (cấp phát `cmd_tracker`, `state→01` hoặc
nhảy thẳng sang sweep) → chờ beat đầu nếu cần (`state→10/11` theo
`pool_stride`) → quét phát `io_dma_req` liên tục tới khi hết vùng (`state→00`)
‖ song song `cmd_tracker` đếm `io_dma_resp_valid` tới khi đủ rồi phát
`io_completed`.

---

*(Các mục 2. Port Specification, 3. Operation Flow, 4–5. Sub-module,
6. Known Limitations — chưa viết, xem khung sườn tại `PLAN_StoreController_Doc.md`.)*
