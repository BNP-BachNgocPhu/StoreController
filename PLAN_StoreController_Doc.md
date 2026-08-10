# Khung sườn báo cáo StoreController — Module Design Review

> **Trạng thái:** OUTLINE / DRAFT — đây là khung mục lục + tóm tắt nội dung dự
> kiến cho từng phần, KHÔNG phải bản báo cáo hoàn chỉnh. Mirror cấu trúc
> `document/ReservationStation/ReservationStation.md`, điều chỉnh cho đúng
> kiến trúc thật của StoreController.
>
> **Quy ước trích dẫn RTL (đã chốt với user 2026-08-04):** KHÔNG dùng `.scala`.
> Mọi trích dẫn trong toàn bộ khung sườn này (và báo cáo sau này) chỉ neo vào
> `<TênFile>.sv:DÒNG` của 4 file RTL hiện có tại `document/StoreController/`:
> `StoreController.sv` (534 dòng), `DMACommandTracker_1.sv` (136 dòng),
> `Queue2_GemminiCmd.sv` (278 dòng), `ram_2x274.sv` (35 dòng). Toàn bộ số dòng
> dưới đây đã được đọc trực tiếp từ 4 file này trong phiên làm việc hiện tại
> (không lấy qua tóm tắt trung gian) nên có thể tin cậy tại thời điểm viết.
>
> Scaffold cũ (`document/storecontroller` chữ thường, có `.scala` +
> `STORECONTROLLER_DOC_PROMPT.md` 19 kịch bản) đã không còn tồn tại — khung
> sườn này dựng lại từ đầu theo quyết định của user.

---

## 0. Bìa + Document Control + Glossary (chưa viết)

- Tiêu đề: "StoreController — Module Design Review"
- Số hiệu tài liệu: **đề xuất** `VSC-DV-SC-001` (đặt theo mẫu `VSC-DV-RS` của
  ReservationStation) — **cần user xác nhận số hiệu chính thức**
- Version / Ngày / Trạng thái, bảng Revision History (để trống, điền khi có
  bản v0.1 thật)
- Bảng thuật ngữ: có thể tách riêng `BangThuatNgu_StoreController.md` (mirror
  `BangThuatNgu_ReservationStation.md`) hoặc gộp vào đầu báo cáo chính — **cần
  quyết định**

## 1. Tổng quan hệ thống & Nguyên lý hoạt động

**1.1 Mô tả tổng quan** — StoreController là khối "mvout" của Gemmini: nhận
lệnh RoCC đã được giải mã (CONFIG_STORE hoặc MVOUT/STORE_SPAD), rút dữ liệu từ
scratchpad hoặc accumulator, phát chuỗi yêu cầu DMA (`io_dma_req`) ghi ra bộ
nhớ ngoài. Hỗ trợ 3 chế độ quét: (a) tuyến tính theo `stride` cấu hình (mvout
thường), (b) pooling (giảm mẫu 2D trước khi ghi ra), (c) "1D-block"
(`mvout_1d_enabled`) — chế độ này **tái dùng field pooling** để đánh dấu, là
một quirk cần giải thích kỹ (xem §2.2).

**1.2 Vị trí trong hệ thống** — Hình 1 (placeholder): StoreController nhận
lệnh MVOUT-class do ReservationStation issue tới hàng ST, cùng cấp với
LoadController/ExecuteController trong cụm Controller của Gemmini.

**1.3 Tóm tắt sub-module & khối chức năng nội bộ** — Hình 2 (placeholder).
Có **2 sub-module thật** (instance riêng trong `StoreController.sv:390,500`):
- `cmd_q : Queue2_GemminiCmd` — đệm lệnh vào (2 tầng, 274-bit)
- `cmd_tracker : DMACommandTracker_1` — theo dõi request DMA đang bay

`Queue2_GemminiCmd` bên trong lại instantiate `ram_2x274` (RAM leaf, đánh dấu
`// VCS coverage exclude_file` — `ram_2x274.sv:2`).

Khối chức năng nội bộ (logic thuần trong `StoreController`, không phải
sub-module riêng biệt):
| # | Khối | Vai trò |
|---|---|---|
| a | Command Decode/Classify | `dst_is_spad` (sv:220), `DoConfig` (sv:225) |
| b | Config cache | 12 thanh ghi: `stride/activation/acc_scale/pool_*` (sv:191-204) |
| c | FSM điều khiển trung tâm | `control_state` 2-bit, 4 trạng thái (sv:190) |
| d | Sinh yêu cầu DMA | tính `vaddr/laddr/len/block/pool_en/store_en` (sv:513-527) |
| e | Counter-event tap | 4 tín hiệu `io_counter_event_signal_11..14` (sv:529-532) |

**1.4 Nguyên lý hoạt động từng bước** (tóm tắt, sẽ viết chi tiết sau):
CONFIG_STORE nạp thanh ghi khi `control_state==00` →  lệnh MVOUT vào `cmd_q`
→ khi `state==00` và không phải config: cấp phát 1 slot `cmd_tracker`, chuyển
`state==01` (chờ `io_dma_req` đầu tiên được `io_dma_req_ready` chấp nhận,
sv:298-300) → rẽ nhánh `state==10` (quét tuyến tính/1D) hoặc `state==11` (quét
pooling) tuỳ `pool_stride` → phát nhiều `io_dma_req` liên tiếp cho đến khi quét
hết (sv:265-266) → quay về `state==00`. Song song, `cmd_tracker` đếm số phản
hồi `io_dma_resp_valid`; khi đủ số lượt, phát `io_completed` báo ROB.

## 2. Đặc tả cổng (Port Specification)

**2.1 Bảng IO đầy đủ** — nhóm theo interface (chưa viết bảng chi tiết, chỉ liệt
kê nhóm):
- Clock/Reset
- `io_cmd` (Decoupled, input) — RoCC command + `rob_id[5:0]` + `from_matmul_fsm`/`from_conv_fsm`
- `io_dma_req` (Decoupled, output) — `vaddr[39:0]`, `laddr` (sub-bundle:
  `is_acc_addr`, `accumulate`, `read_full_acc_row`, `garbage[11:0]`,
  `garbage_bit`, `data[12:0]`), `dest`, `acc_act[2:0]`, `acc_scale[35:0]`,
  `len[15:0]`, `block[7:0]`, `status` (pass-through nguyên khối từ `io_cmd`,
  nên tô đỏ theo quy ước RS), `pool_en`, `store_en`
- `io_dma_resp_valid` (input, 1 bit)
- `io_completed` (Decoupled, output) — `rob_id[5:0]`
- `io_busy` (output)
- `io_counter_event_signal_11..14` (output, xem §3.0)

**2.2 Bảng giải mã funct/rs1/rs2** (đã xác minh trực tiếp từ RTL):
| Trường | Điều kiện/công thức | Nguồn (.sv) |
|---|---|---|
| `dst_is_spad` | `funct == 7'h17` | sv:220 |
| `DoConfig` | `funct==7'h0 & rs1[1:0]==2'h2` | sv:225 |
| `stride` (config) | `rs2[31:0]` | sv:310 |
| `activation` (config) | `rs1[3:2]` | sv:311 |
| `pool_stride` (config) | `rs1[5:4]` | sv:312 |
| `pool_size` (config) | `rs1[7:6]` | sv:313 |
| `acc_scale` (config) | `{rs1[23:20], rs2[63:32]}`, **bỏ qua nếu `rs2[63:32]==0xFFFFFFFF`** (sentinel "giữ nguyên") | sv:315-316 |
| `pool_out_dim/orows/ocols` (config) | `rs1[31:24]/[55:48]/[63:56]`, chỉ latch khi `pool_stride\|pool_size != 0` | sv:321-324 |
| `pool_porows/pocols/upad/lpad` (config) | `rs1[39:32]/[47:40]/[9:8]/[11:10]`, chỉ latch khi `pool_stride!=0` | sv:326-330 |
| `mvout_1d_enabled` | `(pool_size!=0) & (pool_stride==0)` — **tái dùng field pooling**, quirk cần chú thích riêng | sv:209 |
| MVOUT `vaddr` cơ sở | `rs1[39:0]` (hoặc `rs1[31:0]`+offset nếu spad) | sv:514 |
| MVOUT `rows-1` | `rs2[53:48]` | sv:91,269 |
| MVOUT `cols`/blocks | `rs2[38:32]` | sv:221-222 |
| MVOUT laddr hint | `rs2[31]/[30]/[29]` = `is_acc_addr`/`accumulate`/`read_full_acc_row` | sv:515-516,232 |
| MVOUT laddr data | `rs2[25:14]`=garbage, `[13]`=garbage_bit, `[12:0]`=data | sv:518-520 |

## 3. Luồng hoạt động (Operation Flow)

**3.0 Kiến trúc nội bộ — FSM điều khiển trung tâm**
`control_state` (`reg[1:0]`, sv:190, reset về `2'h0` tại sv:276):
| Giá trị | Tên đề xuất | Ý nghĩa |
|---|---|---|
| `00` | IDLE | Chờ lệnh hợp lệ từ `cmd_q`; nếu `DoConfig` thì latch thanh ghi cấu hình; nếu không thì cấp phát `cmd_tracker` |
| `01` | WAIT_FIRST_BEAT | Chờ `io_dma_req` đầu tiên được `io_dma_req_ready` chấp nhận (sv:298-300) |
| `10` | SWEEP_LINEAR | Quét tuyến tính/1D bằng `row_counter`/`block_counter`, kết thúc khi cả hai chạm giá trị cuối (sv:265,302-303) |
| `11` | SWEEP_POOL | Quét pooling bằng 4 counter lồng nhau `porow/pocol/wrow/wcol`, kết thúc theo `last_row_1` (sv:266,302) |

12 thanh ghi cấu hình (`stride, activation, acc_scale, pool_stride, pool_size,
pool_out_dim, pool_porows, pool_pocols, pool_orows, pool_ocols, pool_upad,
pool_lpad`) + 6 bộ đếm quét (`row_counter, block_counter, porow_counter,
pocol_counter, wrow_counter, wcol_counter`) đều reset về 0 (sv:277-294).

3 assertion non-synthesis:
| Dòng | Nội dung | Ghi chú |
|---|---|---|
| sv:243-247 | so sánh `rs1[1:0]` với chính nó | **Điều kiện luôn sai → assertion không bao giờ fail trên silicon này** — nghi là lỗi khi trích xuất RTL (có thể ý gốc là so sánh 2 lệnh khác nhau); cần đối chiếu `.scala` gốc trước khi kết luận, nêu rõ trong Known Limitations thay vì coi là "đã verify" |
| sv:249-254 | cấm block-mvout khi `read_full_acc_row` | Kiểm chứng được bằng test âm (S10) |
| sv:255-260 | cấm block-mvout khi pooling/1D | Kiểm chứng được bằng test âm (S11) |

**3.1–3.N Kịch bản test — DANH SÁCH ĐỀ XUẤT, CHƯA CHẠY, CẦN USER DUYỆT:**
| ID | Kịch bản |
|---|---|
| S1 | CONFIG_STORE nạp `stride/activation/acc_scale` cơ bản |
| S2 | CONFIG nạp tham số pooling đầy đủ (`pool_stride/size/out_dim/porows/pocols/orows/ocols/upad/lpad`) |
| S3 | `acc_scale` sentinel `0xFFFFFFFF` → giữ nguyên giá trị cũ, không ghi đè |
| S4 | MVOUT tuyến tính từ SPAD (`dst_is_spad=1`), nhiều block |
| S5 | MVOUT tuyến tính từ Accumulator (`is_acc_addr`), có/không `accumulate` |
| S6 | MVOUT chế độ 1D (`mvout_1d_enabled=1`) |
| S7 | MVOUT chế độ pooling đầy đủ (quét 2D lồng 4 counter) |
| S8 | Back-pressure kéo dài trên `io_dma_req_ready` |
| S9 | Timing `io_completed`/`io_busy` xuyên suốt 1 giao dịch qua `cmd_tracker` |
| S10 | (âm) block-mvout + `read_full_acc_row` → assertion sv:249 phải nổ |
| S11 | (âm) block-mvout + pooling/1D → assertion sv:255 phải nổ |
| Q1..Qn | `DMACommandTracker_1`: cấp phát khi đầy (`io_alloc_ready=0`), đếm `bytes_left` đúng theo từng `io_request_returned_valid`, hoàn thành đúng lúc `bytes_left==0`, 2 assertion sv:86-96 |
| R1..Rn | `ram_2x274`: ghi/đọc, đọc-trước-ghi cùng địa chỉ (lưu ý: đọc là tổ hợp, không đồng bộ — xem §5) — cân nhắc có cần TB riêng hay gộp vào nhóm Q |

**3.N+1 Bảng tổng hợp self-check** — để trống, điền sau khi có testbench thật
chạy qua `run_selfcheck.sh`-style script (chưa viết).

## 4. Sub-module: DMACommandTracker_1

Chỉ có **1 slot duy nhất** (`cmds_0_valid/tag_rob_id/bytes_left`,
DMACommandTracker_1.sv:78-80) — **lưu ý: khác với ghi chú "3 slot" trong
memory cũ (2026-07-08)**; bản `.sv` hiện tại đã đọc trực tiếp chỉ có 1 slot,
cần đối chiếu lại nếu tìm thấy bản RTL khác. `bytes_left` đếm **số lượt phản
hồi** `io_request_returned_valid` (trừ 1 mỗi lần, DMACommandTracker_1.sv:107),
KHÔNG phải số byte thật — tên field `bytes_to_read` dễ gây hiểu lầm, nên chú
thích rõ trong glossary. `io_completed` phát khi `bytes_left==0 & valid`
(DMACommandTracker_1.sv:81). 2 assertion: `cmds_0_valid` phải đang bận khi có
response về (sv:88, bắt response lệch slot) và ngầm định `bytes_left>=1` khi
có response về (sv:89-95, bắt over-completion).

## 5. Sub-module: Queue2_GemminiCmd + ram_2x274

`Queue2_GemminiCmd` = hàng đợi Decoupled chuẩn Chisel `Queue(GemminiCmd, 2)`,
đệm lệnh RoCC 274-bit giữa `io_cmd` bên ngoài và logic điều khiển bên trong
(instantiate tại StoreController.sv:390). `ram_2x274` = RAM leaf 2 dòng ×
274 bit, **ghi đồng bộ** theo `W0_clk` (ram_2x274.sv:15-18) nhưng **đọc tổ
hợp/không đồng bộ** — `R0_data` gán trực tiếp theo `R0_addr/R0_en`, không có
khối `always @(posedge R0_clk)` cho đường đọc (ram_2x274.sv:33) — cần verify
đây có đúng ý đồ thiết kế (độ trễ đọc = 0 chu kỳ) hay là điểm cần lưu ý riêng.
Đánh dấu `// VCS coverage exclude_file` (ram_2x274.sv:2) → nên có mục riêng
"Phạm vi coverage" trong báo cáo ghi rõ khối này bị loại khỏi coverage — **đây
là hạng mục MỚI so với template RS (RS không có RAM leaf tương tự trong bộ
tài liệu đã khảo sát)**.

## 6. Hạn chế đã biết (Known Limitations)

Để trống — điền sau khi phân tích sâu hơn. Ứng viên đầu tiên: assertion "chết"
tại sv:243-247 (điều kiện luôn sai, không bao giờ bắt được lỗi thật).

---

## Việc còn mở — cần user xác nhận trước khi viết nội dung đầy đủ

1. Số hiệu tài liệu chính thức (đề xuất `VSC-DV-SC-001`).
2. Glossary: tách file riêng hay gộp vào báo cáo chính?
3. Danh sách kịch bản S1–S11 + Q/R ở trên — giữ nguyên, đổi tên, hay bổ sung?
4. Assertion "chết" sv:243-247 — có cần đối chiếu lại `.scala` (dù đã quyết
   định không dùng .scala để trích dẫn) chỉ để XÁC MINH đây có phải lỗi khi
   sinh RTL hay không, trước khi ghi vào Known Limitations?
5. `ram_2x274`/`Queue2_GemminiCmd` — 1 chương gộp (§5) hay tách 2 chương riêng
   như DMACommandTracker (§4)?
6. Diagram: dùng 2 tầng `sodokhoi_N`/`blk_N` như RS, hay chỉ 1 tầng cho
   StoreController (số khối ít hơn RS)?
