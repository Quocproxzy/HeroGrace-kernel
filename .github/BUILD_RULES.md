# QUY TẮC BẮT BUỘC KHI BUILD & ĐÓNG GÓI KERNEL HEROGRACE-KERNEL (HEROLTE / ONE UI 8.5)

## 1. Môi trường biên dịch (KHÔNG build cục bộ)
- Tuyệt đối không chạy `make` / `gcc` / `clang` trên máy cục bộ. Chỉ build trên GitHub Actions (`.github/workflows/build-herolte.yml`), nhánh làm việc chính là `OneUI-8-exp`.
- Dùng toolchain `gcc-aarch64-linux-gnu` (`CROSS_COMPILE=aarch64-linux-gnu-`), build **in-tree** (không dùng `O=out` để tránh lỗi thiếu `firmware/apm_8890_evt1.h`), kèm cờ `-mstrict-align` trong `KCFLAGS` để chống Alignment Fault trên Exynos 8890 ARM64.
- Các action trong workflow luôn dùng phiên bản hỗ trợ Node 24 (`actions/checkout@v5` trở lên, `actions/upload-artifact@v5` trở lên; hiện đang dùng `@v7`).

## 2. Cấu hình bắt buộc cho One UI 8.5 (Android 16) & Headless S7
- Giữ nguyên các bản vá đã tích hợp trong nhánh `OneUI-8-exp`:
  - `EROFS` (`fs/erofs/`, `CONFIG_EROFS_FS=y`, `CONFIG_EROFS_FS_ZIP=y`)
  - `PSI` (`kernel/sched/psi.c`, `CONFIG_PSI=y`)
  - `FAKE_UNAME_5_4` (`init/Kconfig`, `kernel/sys.c`, `CONFIG_FAKE_UNAME_5_4=y`)
  - `KernelSU-Next` (`drivers/kernelsu/`, `KSU_VERSION=33355`, `UAPI=6`, Manual Hook `CONFIG_KSU_MANUAL_HOOK=y`, tắt `CONFIG_KSU_DEBUG`, bật `CONFIG_NOMOUNT=y` qua `fs/nomount/`)
  - `SUSFS v1.5.5` (`fs/susfs.c`, `CONFIG_KSU_SUSFS=y`, đấu nối `SUSFS_MAGIC=0xFAFAFAFA` qua `SYS_reboot`, tắt `CONFIG_KSU_SUSFS_ENABLE_LOG`)
  - Bản vá `decon_wait_for_vsync` (`drivers/video/fbdev/exynos/decon_8890/decon_core.c`) cho máy S7 tháo màn hình (headless)
  - Bản vá `put_unaligned_le32` / `get_unaligned_le32` (`drivers/dma/pl330.c`) chống Alignment Fault trên DMA uncached

## 3. Quy chuẩn đóng gói AnyKernel3 (`.zip` flash TWRP)
- Trong `anykernel.sh`, các biến cấu hình bắt buộc **viết HOA** cho khớp `ak3-core.sh` và dùng chuẩn xuống dòng Unix (`LF`):
  ```sh
  BLOCK=/dev/block/platform/155a0000.ufs/by-name/BOOT;
  IS_SLOT_DEVICE=0;
  RAMDISK_COMPRESSION=auto;
  PATCH_VBMETA_FLAG=auto;
  ```
- Exynos 8890 dùng `boot.img` `HEADER_VER 0`, nên file DTB biên dịch từ `exynos8890_Treble.dtsi` bắt buộc phải đặt tên là **`dt`** (không đặt là `dtb`) ở thư mục gốc của gói zip.
- Cấu trúc nén của `HeroGrace-herolte-AnyKernel3.zip` phải đặt `anykernel.sh`, `Image`, `dt`, `META-INF/`, `tools/` nằm trực tiếp ở cấp root của file zip (không lồng thêm thư mục cha).
- Tách riêng 2 Artifact trên GitHub Actions: `HeroGrace-herolte-AnyKernel3-<sha>` (chỉ chứa duy nhất `HeroGrace-herolte-AnyKernel3.zip`, bỏ `Image` và `dtb.img` thô) và `Ambatukam-Next-APK-<sha>` (chứa `Ambatukam-Next.apk`, ký bằng `.github/assets/ambatukam.jks`).
- Xuất thẳng bản phát hành Pre-Release (`softprops/action-gh-release@v2`, tag `build-<run_number>`) đính kèm trực tiếp 2 file trần `HeroGrace-herolte-AnyKernel3.zip` và `Ambatukam-Next.apk` — tải trực tiếp từ mục **Releases** trên GitHub để flash/cài ngay, không bị bọc 2 lớp zip như Actions Artifacts.
- Lưu ý: `Source code (zip)` và `Source code (tar.gz)` là mã nguồn tự động của GitHub Release, không dùng để flash.
