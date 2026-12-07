# HƯỚNG DẪN CHỤP ẢNH THỰC TẾ CHO BÁO CÁO ĐỒ ÁN

File này liệt kê các ảnh thực tế cần chụp để chèn vào `BaoCao_DoAnTotNghiep.md`. Các sơ đồ (Use Case, FSM, kiến trúc, sơ đồ khối, lưu đồ, sơ đồ nguyên lý vẽ lại, biểu đồ) đã có sẵn trong thư mục `images/` và **không** nằm trong danh sách này. Mã ảnh (`A-xx`: Hệ thống A, `B-xx`: Hệ thống B) trùng với mã ghi trong các placeholder `[INSERT IMAGE: ảnh thực tế …]` của báo cáo.

## 1. Lưu ý chung

### 1.1. An toàn khi chụp

* Mọi ảnh có động cơ đang quay chỉ chụp khi **bánh xe không chạm đất**, được cố định trên giá; không đưa tay hoặc điện thoại lại gần nan hoa.
* Bench supply đặt 48 V, **giới hạn dòng tối đa 2 A** trước khi nối vào module.
* Chỉ thay đổi dây đo hoặc kẹp que đo khi đã tắt cả nguồn bench supply và nguồn board STM32. Kẹp đất của que đo oscilloscope luôn nối vào **GND tín hiệu** (P11-10 hoặc chân 6 của SNR8503M), không kẹp vào dây pha U/V/W.
* Một người thao tác (tay ga, phanh), một người chụp; không vừa giữ máy chụp vừa vặn ga.

### 1.2. Ảnh chụp mạch và bàn thử

* Chụp thẳng góc, đủ sáng, nền trơn (tờ giấy trắng hoặc tấm thảm chống tĩnh điện), tránh bóng đổ và lóa.
* Độ phân giải tối thiểu 1920 × 1080; lưu định dạng `.jpg` chất lượng cao.
* Có thể dán nhãn giấy nhỏ (ví dụ "P11", "TP2", "Q1") để người đọc nhận ra các khối; tránh để lộ thông tin cá nhân hoặc mật khẩu Wi-Fi trong khung hình.

### 1.3. Ảnh oscilloscope (một kênh)

* Ưu tiên dùng chức năng lưu ảnh màn hình của oscilloscope (USB) thay vì chụp bằng điện thoại; nếu chụp bằng điện thoại thì chụp thẳng, không lóa.
* Trên màn hình cần đọc được: **V/div, time/div, kiểu ghép (DC), mức và cạnh kích (trigger)**, và các giá trị đo tự động **tần số, độ rộng xung dương / hệ số chu kỳ, Vmax hoặc Vpp**.
* Ghi lại ngay điều kiện đo (vị trí tay ga/VR1, giá trị PWM và tốc độ đang hiển thị trên LCD, giới hạn tốc độ đang đặt) để viết chú thích và điền bảng kết quả.

### 1.4. Đặt tên file

Đặt tên theo mã ảnh để dễ chèn vào LaTeX, ví dụ `A-08_scope_TP1_PC6.jpg`, và lưu chung một thư mục (ví dụ `photos/`).

## 2. Ảnh của Hệ thống A

| Mã | Nội dung cần chụp | Điểm đo / thông tin phải thấy trong ảnh | Gợi ý cài đặt | Vị trí chèn trong báo cáo |
|---|---|---|---|---|
| A-01 | **Toàn cảnh bàn thử Hệ thống A**: bench supply, board STM32F407 (LCD sáng), testboard P11, module SNR8503M, động cơ moay-ơ với bánh xe được nâng khỏi mặt đất, oscilloscope, VOM | Thấy rõ bánh xe không chạm đất; dây nguồn 48 V tới module; dây từ P11 tới module; màn hình bench supply | Chụp góc rộng, hơi cao; có thể dán nhãn tên từng khối | Mục 4.1.1 – **Hình 4.1** |
| A-02 | **Bánh xe được nâng khỏi mặt đất** và cách cố định (giá đỡ, kẹp) | Khoảng hở giữa lốp và mặt sàn; điểm kẹp giữ khung/trục | Chụp ngang tầm bánh xe | Mục 4.2.3 – **Hình 4.5** |
| A-03 | **Màn hình bench supply** khi module ở trạng thái chờ và khi bánh xe quay ở các mức hệ số chu kỳ của Bảng 4.6 (44,5 %, 62 %, 79 %, 100 %) | Điện áp (≈ 48 V), dòng điện, đèn báo giới hạn dòng (CC) không sáng | Mỗi mức một ảnh; ghi kèm tốc độ trên LCD | Số liệu cho cột "Dòng nguồn" của **Bảng 4.6** (mục 4.3.2) và **TC-19** (Bảng 4.4, mục 4.2.5); ảnh có thể đưa vào phụ lục |
| A-04 | **Testboard P11 cắm trên board STM32F407ZGT6** | Header P11, chiều cắm (chân 1), dây ra module SNR8503M và tay ga | Chụp chéo 45° để thấy cả board và testboard | Mục 3.4 – **Hình 3.3** |
| A-05 | **Testboard P11 – mặt linh kiện** | Hai transistor 2N3904 (Q1, Q2), các điện trở 10 kΩ / 4,7 kΩ / 100 Ω, bộ chia 47 kΩ / 100 kΩ, bộ chia 10 kΩ / 15 kΩ và tụ 100 nF | Chụp thẳng từ trên xuống, nét; dán nhãn ba khối "PWM out", "FG in", "Throttle in" | Mục 3.4 – **Hình 3.2a** |
| A-06 | **Testboard P11 – mặt hàn** | Mối hàn, đường nối GND chung | Chụp thẳng, ánh sáng xiên nhẹ để thấy mối hàn | Mục 3.4 – **Hình 3.2b** |
| A-07 | **Kết nối module SNR8503M** | Cọc nguồn VCC/GND (dây từ bench supply), ba dây pha U/V/W, đầu nối Hall 5 sợi, cổng điều khiển (chân 6 GND, 8 VSP/PWM, 9 FG, 11 CW/CCW); LED trạng thái của module | Chụp cận, đủ sáng để đọc chữ in trên module | Mục 3.3 – **Hình 3.1** |
| A-08 | **Oscilloscope tại TP1 = PC6 (P11-6)**: PWM do STM32 tạo | Dạng sóng vuông 0/3,3 V; số đo **tần số ≈ 5,00 kHz**, **hệ số chu kỳ**, **Vmax ≈ 3,3 V** | 1 V/div, 50–100 µs/div, trigger cạnh lên mức ≈ 1,6 V; VR1 ở khoảng giữa hành trình (ảnh đưa vào báo cáo). Để điền TC-05, đo thêm ở hai vị trí VR1 khác (thấp, cao) và ghi lại số đo | Mục 4.3.4 – **Hình 4.7a**; số liệu cho **TC-05** |
| A-09 | **Oscilloscope tại TP2 = chân 8 VSP/PWM của SNR8503M** (sau tầng 2 × 2N3904), **cùng vị trí VR1 với A-08** | Dạng sóng 0/≈ 5 V, **cùng pha** (không đảo) và cùng hệ số chu kỳ với A-08; số đo tần số, hệ số chu kỳ, Vmax | 2 V/div, cùng time/div với A-08, trigger cạnh lên mức ≈ 2,5 V; để điền TC-06, đo ở cùng ba vị trí VR1 như A-08 | Mục 4.3.4 – **Hình 4.7b**; mục 2.4.1 (mức cao thực tế tại chân 8); số liệu cho **TC-06** |
| A-10 | **Oscilloscope tại TP3 = chân 9 FG của SNR8503M** khi bánh xe quay ổn định | Xung 0/5 V; số đo **tần số FG**; ghi kèm tốc độ hiển thị trên LCD (ví dụ ≈ 90 Hz ở 15 km/h) | 2 V/div, 5 ms/div, trigger cạnh lên | Mục 4.3.4 – **Hình 4.8a**; số liệu cho **TC-08** |
| A-11 | **Oscilloscope tại TP4 = PC7 (P11-8)**, sau bộ chia 47 kΩ / 100 kΩ, cùng tốc độ với A-10 | Xung 0/≈ 3,4 V, cùng tần số với A-10 | 1 V/div, 5 ms/div | Mục 4.3.4 – **Hình 4.8b**; số liệu cho **TC-08** |
| A-12 | **Oscilloscope tại TP2 khi nhấn RESET board STM32** trong lúc đang có PWM | Trước khi reset: PWM; sau khi reset: đường phẳng ≈ 0 V (fail-safe), giữ mức thấp vì bộ điều khiển ở trạng thái ARMING khi VR1 khác 0 | Chế độ Roll hoặc Single, 50–100 ms/div, 2 V/div. Để đủ TC-07, quan sát thêm khi đang nạp firmware và khi rút nguồn board STM32 (chụp nếu cần) | Mục 4.3.4 – **Hình 4.9**; số liệu cho **TC-07** |
| A-13 | **VOM đo +5 V tại TP5 = P11-9** (so với P11-10) | Màn hình VOM và vị trí hai que đo | Thang DC V | Minh chứng **TC-04** (có thể đưa vào phụ lục) |
| A-14 | **VOM đo tay ga ngoài tại TP6**: điện áp dây tín hiệu tay ga và điện áp tại PC3 (P11-5), ở hai trạng thái nhả ga và hết ga (4 ảnh hoặc ghép 1 ảnh) | Màn hình VOM; tay ga ở trạng thái tương ứng; LCD hiển thị THR 0 % / 100 % | Thang DC V | Minh chứng **TC-09** (có thể đưa vào phụ lục) |
| A-15 | **LCD thực tế khi bánh xe đang quay** (trạng thái DRIVE) | Tốc độ km/h, MAX, thanh THR/OUT, PWM, vòng/phút | Chụp thẳng, tắt đèn flash, giảm lóa | Mục 4.1.1 – **Hình 4.2** |
| A-16 | **LCD khi bóp phanh** (trạng thái BRAKE) | Chữ BRAKE, "Brake ON", PWM 0 % | Như A-15 | Mục 4.3.4 – **Hình 4.10a**; minh chứng **TC-12** |
| A-17 | **LCD màn hình Max speed** sau khi đổi giá trị và lưu | Giá trị km/h, thanh trượt, dòng "Saved" | Như A-15 | Mục 4.3.4 – **Hình 4.10b**; minh chứng **TC-16** |
| A-18 | **Ảnh chụp màn hình trang web** trên điện thoại/laptop (địa chỉ 192.168.4.1) khi bánh xe đang quay, và sau khi đặt tốc độ tối đa | Telemetry (tốc độ, PWM, trạng thái), nhật ký, thông báo kết quả đặt tốc độ tối đa | Dùng chức năng chụp màn hình của điện thoại; **che hoặc không để lộ mật khẩu Wi-Fi** | Mục 3.2.8 và mục 4.3.4 – **Hình 4.11**; minh chứng **TC-17, TC-18** |
| A-19 | **Ảnh chụp màn hình terminal RS232**: nhật ký khởi động (`EXTSRAM self-test: PASS`, nguyên nhân reset, cấu hình đọc từ EEPROM) và kết quả lệnh `status`, `tasks` | Các dòng nhật ký đọc được | Chụp màn hình máy tính (không chụp bằng điện thoại) | Mục 4.1.2 – **Hình 4.3** |
| A-20 | *(Tùy chọn)* **LCD hiển thị lỗi của module** ở giai đoạn 4 (module đã cấp nguồn, **chưa nối động cơ**), sau khi vặn ga | Dòng lỗi MOD và mã lỗi; LED module nháy theo mã | Chỉ làm khi động cơ chưa nối; không cố tạo lỗi kẹt rotor bằng cách giữ bánh xe | Minh chứng **TC-20** (mục 4.2.5) |
| A-21 | *(Tùy chọn)* **Oscilloscope tại TP2 khi bóp phanh** trong lúc bánh xe quay | PWM tắt ngay tại thời điểm bóp phanh, giữ mức thấp khi phanh còn bóp | Chế độ Roll, 50–100 ms/div | Minh chứng **TC-12** (có thể ghép với Hình 4.9) |
| A-22 | **Oscilloscope tại TP8: tín hiệu Hall H1 (hoặc H2, H3) tại cổng Hall của SNR8503M** khi quay bánh xe bằng tay | Xung 0/≈ 5 V; ghi lại số chu kỳ khi quay đúng một vòng bánh xe (mong đợi 26). Có thể chụp thêm VOM đo từng dây ở các vị trí dừng để ghi thứ tự 6 mã Hall | 2 V/div; chế độ Roll hoặc 50–200 ms/div; kẹp đất vào chân 12 (GND Hall). Module đã cấp nguồn nhưng LCD phải hiển thị PWM 0 % trước khi quay bánh bằng tay | Mục 4.3.4 – **Hình 4.12**; số liệu cho **TC-21** |

## 3. Ảnh của Hệ thống B (đang phát triển)

Các ảnh này chỉ minh họa phần cứng đã hoàn thành và các phép đo gỡ lỗi; báo cáo không trình bày kết quả vận hành của Hệ thống B.

| Mã | Nội dung cần chụp | Điểm đo / thông tin phải thấy trong ảnh | Gợi ý cài đặt | Vị trí chèn trong báo cáo |
|---|---|---|---|---|
| B-01 | **Testboard Hệ thống B – mặt linh kiện** | Module Blue Pill, ba IR2104 (U5, U6, U8), sáu MOSFET IRFB4115 (Q1–Q6), tụ bus 3 × 220 µF, khối nguồn XL7015/XL1509/AMS1117, shunt và MCP601, cầu chì F1/F2, các đầu nối pha P7/P8/P11 (U/V/W) và đầu nối Hall P6/P12 | Chụp thẳng, dán nhãn các khối như trong Hình 2.4. Lưu ý: P11 ở đây là đầu nối pha W của testboard Hệ thống B, khác header P11 của board STM32F407; ghi rõ trong chú thích | Mục 3.5.1 – **Hình 3.4a** |
| B-02 | **Testboard Hệ thống B – mặt hàn / đường mạch công suất** | Đường VBAT_POWER, POWER_GND, điểm nối đất NT1 | Ánh sáng xiên để thấy mối hàn | Mục 3.5.1 – **Hình 3.4b** |
| B-03 | **VOM đo các nguồn logic** 12 V, 5 V, 3,3 V (đã tháo F2, nguồn giới hạn dòng thấp) | Màn hình VOM và vị trí que đo cho từng mức | Thang DC V; có thể ghép 3 ảnh | Mục 3.5.3 – **Hình 3.6** |
| B-04 | *(Khi đã đo)* **Oscilloscope tại HO–VS hoặc LO** của một IR2104 với tổ hợp $\overline{SD}$/IN tĩnh hoặc PWM, **chưa cấp nguồn công suất** | Mức ≈ 12 V khi kênh tương ứng bật; ghi rõ tổ hợp $\overline{SD}$/IN | 5 V/div. Chỉ đo ở giai đoạn 3: đã tháo F2, chưa có nguồn công suất và đã kiểm tra bằng VOM rằng VBAT_POWER – POWER_GND ≈ 0 V (tụ bus đã xả). Khi đó VS ≈ 0 V nên điện áp HO so với GND xấp xỉ HO–VS. HO–VS giảm dần nếu giữ IN = 1 (điện trở 10 kΩ cổng–nguồn xả tụ bootstrap, mục 1.3.3), nên dùng chế độ Single kích tại lúc chuyển IN lên 1, hoặc đưa PWM vào IN. Không kẹp đất que đo vào VS hoặc dây pha khi đã có nguồn công suất | Mục 3.5.3 (giai đoạn 3), nếu có |
| B-05 | *(Tùy chọn)* **Bố trí thử Hệ thống B**: nguồn, testboard, động cơ, bánh xe nâng khỏi mặt đất | Giống A-01 | | Mục 3.5.1, nếu cần |

## 4. Bảng kiểm tra trước khi viết LaTeX

| Mã | Đã chụp | Tên file | Điều kiện đo đã ghi (VR1, PWM, tốc độ, giới hạn) |
|---|---|---|---|
| A-01 | ☐ | | |
| A-02 | ☐ | | |
| A-03 | ☐ | | |
| A-04 | ☐ | | |
| A-05 | ☐ | | |
| A-06 | ☐ | | |
| A-07 | ☐ | | |
| A-08 | ☐ | | |
| A-09 | ☐ | | |
| A-10 | ☐ | | |
| A-11 | ☐ | | |
| A-12 | ☐ | | |
| A-13 | ☐ | | |
| A-14 | ☐ | | |
| A-15 | ☐ | | |
| A-16 | ☐ | | |
| A-17 | ☐ | | |
| A-18 | ☐ | | |
| A-19 | ☐ | | |
| A-20 | ☐ | | |
| A-21 | ☐ | | |
| A-22 | ☐ | | |
| B-01 | ☐ | | |
| B-02 | ☐ | | |
| B-03 | ☐ | | |
| B-04 | ☐ | | |
| B-05 | ☐ | | |
