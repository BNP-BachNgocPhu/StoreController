# Testbench kiểm chứng — StoreController

Bảy testbench Verilator dùng để kiểm chứng các mục kiểm chứng trong bộ tài liệu
(mục 7.1 của F1–F7, mục 3.1 của `01_TongQuanVaPortSpec.md`, mục 3.3.5 của F2).

| File | Kiểm chứng cho | Số phép kiểm tra |
|---|---|---|
| `tb1_config_fsm.cpp` | F3 (nạp cấu hình), F4 (số chu kỳ FSM), F5 (địa chỉ tuyến tính), F6 (báo hoàn thành) | 31 |
| `tb2_pooling_1d_backpressure.cpp` | F5 (pooling, vùng đệm, chế độ 1-D), F7 (tải ngược), F6 (nối tiếp hoá) | 40 |
| `tb3_tracker.cpp` | F6 (vòng đời ô theo dõi, khoảng trễ giữa hai lệnh) | 28 |
| `tb4_counters_decode.cpp` | F7 (bốn tín hiệu đếm sự kiện), F2 (lệnh cấu hình sai mã loại) | 19 |
| `tb5_assertion_negative.cpp` | F7 (kích thích âm — assertion `StoreController.sv:249` phải nổ) | 1 |
| `tb6_overview.cpp` | Mục 1.1 (chọn nguồn dữ liệu, cỡ lệnh lớn nhất) | 10 |
| `tb7_dst_is_spad.cpp` | F2 mục 3.3 (nhánh `funct=0x17`, chồng lấn trường bit, tổ hợp hỏng với pooling) | 14 |
| **Tổng** | | **143** |

Kết quả lần chạy gần nhất: **143/143 PASS, 0 lỗi**.

## Cách chạy

Cần Verilator 5.022 và bốn file RTL trong thư mục cha.

```bash
cp ../../*.sv .
verilator --cc --exe --build --public-flat-rw -Wno-fatal \
          --top-module StoreController \
          StoreController.sv Queue2_GemminiCmd.sv DMACommandTracker_1.sv ram_2x274.sv \
          tb1_config_fsm.cpp -o sim1 --Mdir obj1
./obj1/sim1
```

Làm tương tự cho `tb2`…`tb5` (đổi tên file `.cpp`, tên `-o` và `--Mdir`).

**Lưu ý:** `tb5` là kịch bản kích thích âm — nó **phải** kết thúc bằng assertion
nổ và mã thoát khác 0. Đó là kết quả đúng, không phải lỗi.

Tuỳ chọn `--public-flat-rw` là bắt buộc vì các testbench có đọc tín hiệu nội bộ
(`control_state`, các bộ đếm, thanh ghi cấu hình, `cmds_0_*`).
