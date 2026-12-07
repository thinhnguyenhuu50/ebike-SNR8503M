Đóng vai trò là một trợ lý kỹ thuật chuyên viết báo cáo đồ án tốt nghiệp bằng tiếng Việt. Hãy soạn một báo cáo đồ án tốt nghiệp hoàn chỉnh dưới dạng file Markdown (.md), toàn bộ nội dung viết bằng tiếng Việt, có văn phong học thuật, rõ ràng và khách quan.

## 1\. Mục tiêu và định vị hệ thống

* Hệ thống trong báo cáo là MỘT NGUYÊN MẪU (prototype) nhằm khảo sát nguyên lý hoạt động của bộ điều khiển xe đạp điện (e-bike controller). Báo cáo phải nêu rõ đây chưa phải là bộ điều khiển hoàn chỉnh.  
* Có HAI hệ thống riêng biệt cần đề cập rõ ràng:  
  * Hệ thống A (Hệ thống dùng module SNR8503M): Module SNR8503M (tham khảo tài liệu 'SNR8503M_6-80V_20A_HALL_BLDC_MODULE_UserManual_V1.0.pdf') kết hợp với board phát triển STM32F407ZGT6 (tham khảo 'STM32F407ZGT6 Development Board.pdf'), được nạp firmware trong project này. Kèm theo là một testboard nhỏ cắm vào header P11, gồm: mạch PWM out dùng 2 transistor NPN 2N3904; mạch FG speed / fault in gồm điện trở 47 kΩ nối tiếp và 100 kΩ xuống GND; mạch External throttle gồm bộ chia áp 10 kΩ / 15 kΩ và tụ 100 nF.  
  * Hệ thống B (Testboard lớn tự thiết kế): Testboard sử dụng ba driver nửa cầu đơn (Three-Single Half-Bridge Gate Driver) để điều khiển MOSFET (tham khảo 'Schematic_testboard.pdf'). Hệ thống này đang trong quá trình phát triển.  
* Chỉ Hệ thống A hoạt động thành công; trong mục 'Kết quả và thảo luận' chỉ trình bày kết quả của Hệ thống A và nêu rõ Hệ thống B đang được phát triển (chú ý là testboard đã hàn xong, nhưng cắm điện vào vẫn chưa quay được bánh xe).
* Ở những mục mô tả 2 hệ thống, tôi muốn chúng được chia ra thành các mục con riêng.

## 2\. Cấu trúc báo cáo bắt buộc

Chia báo cáo thành các chương/mục logic, có thể chia thêm mục con khi cần. Báo cáo chỉ cần trả lời các chương sau:

1. Cơ sở lý thuyết và Công nghệ: (động cơ BLDC không cảm biến Hall, nguyên lý điều chế PWM, MOSFET và driver cầu H/nửa cầu, giao thức FG và tín hiệu throttle, vi điều khiển STM32F407, module SNR8503M)  
2. Phân tích và thiết kế hệ thống:
   Nội dung tối thiểu cần có trong chương này:
   * Lý do thiết kế hai hệ thống: giải thích mục tiêu khảo sát từ cơ bản đến phức tạp — từ việc chỉ gửi PWM đơn giản (Hệ thống A) đến việc thực sự điều khiển driver và MOSFET (Hệ thống B).  
   * Yêu cầu chức năng và yêu cầu phi chức năng  
   * Kiến trúc tổng quan (cho cả hai hệ thống)  
   * Thiết kế mạch testboard (mạch P11 của Hệ thống A; sơ đồ testboard của Hệ thống B)  
   * Biểu đồ liên quan: ví dụ Use Case diagram, Finite State Machine (FSM), sơ đồ khối, sơ đồ luồng (flowchart). Sử dụng tiếng Anh cho các diagrams
3. Hiện thực hệ thống: (firmware trên STM32F407, kết nối module SNR8503M (sử dụng cấu hình mặc định của module), chế tạo testboard P11, các bước hiện thực của testboard lớn ở mức trạng thái đang phát triển)  
4. Kết quả và kiểm thử :
   * 5.1 Kết quả hiện thực theo phần cứng và phần mềm (chỉ Hệ thống A thành công)  
   * 5.2 Kiểm thử hệ thống: phương pháp kiểm thử, công cụ, quy trình, bảng kết quả  
   * 5.3 Kết quả và thảo luận (chỉ Hệ thống A; nêu Hệ thống B đang được phát triển)  
5. Kết luận:
   * Tổng kết kết quả đạt được  
   * Những mặt còn hạn chế  
   * Hướng phát triển (riêng cho hệ thống khảo sát hiện tại)

## 3\. Ràng buộc thử nghiệm

* Công cụ sử dụng: VOM (đồng hồ vạn năng), Oscilloscope 1 kênh, nguồn DC bench supply 48 V / 2 A.  
* Mọi thử nghiệm chỉ thực hiện khi bánh xe KHÔNG chạm đất (wheel off the ground) — phải nêu rõ trong phần kiểm thử và an toàn.

## 4\. Hình ảnh và sơ đồ

* Các sơ đồ bạn có thể tự tạo (Use Case, FSM, kiến trúc, sơ đồ khối, sơ đồ luồng, bố cục giao diện LCD nếu có) cần được xuất ở dạng PNG/PDF (để tôi chèn vào báo cáo latex) và lưu vào một thư mục riêng, ví dụ images/.  
* Các hình ảnh thực tế (ảnh mạch đã hàn, ảnh testboard, ảnh dao động ký trên oscilloscope, ảnh đo VOM, ảnh bench supply, ảnh bánh xe thử nghiệm) KHÔNG tự tạo; thay vào đó tạo một file Markdown riêng (ví dụ HUONG\_DAN\_CHUP\_ANH.md) liệt kê rõ từng ảnh cần chụp: nội dung, điểm đo cần hiển thị, và vị trí chèn trong báo cáo.

## 5\. Yêu cầu đầu ra

* Xuất ra file BaoCao\_DoAnTotNghiep.md hoàn chỉnh, đánh số chương/mục, tiêu đề rõ ràng.  
* Sử dụng bảng, danh sách, khối mã và công thức dạng Latex khi cần thiết.  
* Có chỗ đánh dấu placeholder \[INSERT IMAGE: ...\] tham chiếu tới thư mục images/ hoặc file hướng dẫn chụp ảnh.  
* Giữ văn phong học thuật, không khẳng định quá mức.  
* Nếu thiếu thông tin cụ thể (thông số firmware, kết quả đo), để placeholder dạng \[TODO: ...\] thay vì tự bịa số liệu.
* Tôi dự định sẽ dùng file DoAnTotNghiep.md để viết báo cáo LaTeX trong một folder khác.