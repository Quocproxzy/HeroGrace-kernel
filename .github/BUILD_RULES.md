# QUY TẮC BẮT BUỘC KHI BUILD & ĐÓNG GÓI KERNEL HEROGRACE-KERNEL (HEROLTE / ONE UI 8.5)

## 1. Môi trường biên dịch (KHÔNG build cục bộ)
- Tuyệt đối không chạy `make` / `gcc` / `clang` trên máy cục bộ. Chỉ build trên GitHub Actions (`.github/workflows/build-herolte.yml`), nhánh làm việc chính là `OneUI-8-exp`.
- Dùng toolchain `gcc-aarch64-linux-gnu` (`CROSS_COMPILE=aarch64-linux-gnu-`), build **in-tree** (không dùng `O=out` để tránh lỗi thiếu `firmware/apm_8890_evt1.h`), kèm cờ `-mstrict-align` trong `KCFLAGS` để chống Alignment Fault trên Exynos 8890 ARM64.
- Các action trong workflow luôn dùng phiên bản hỗ trợ Node 24 (`actions/checkout@v7`, `actions/cache@v6`, `actions/upload-artifact@v7`, `actions/setup-java@v6`, `gradle/actions/setup-gradle@v6`).

## 2. Cấu hình bắt buộc cho One UI 8.5 (Android 16) & Headless S7
- Giữ nguyên các bản vá đã tích hợp trong nhánh `OneUI-8-exp`:
  - `EROFS` (`fs/erofs/`, `CONFIG_EROFS_FS=y`, `CONFIG_EROFS_FS_ZIP=y`)
  - `PSI` (`kernel/sched/psi.c`, `CONFIG_PSI=y`)
  - `FAKE_UNAME_5_4` (`init/Kconfig`, `kernel/sys.c`, `CONFIG_FAKE_UNAME_5_4=y`)
  - `KernelSU-Next` (`drivers/kernelsu/`, `KSU_VERSION=33355`, `UAPI=6`, Manual Hook `CONFIG_KSU_MANUAL_HOOK=y`, tắt `CONFIG_KSU_DEBUG`, bật `CONFIG_NOMOUNT=y` qua `fs/nomount/`)
  - Bắt buộc giữ nguyên: `CONFIG_WLAN_GRACE` (cho firmware `c0_plus_blob` & SoftAP), `CONFIG_MST_SECURE_GPIO` (tránh TrustZone EINT panic lúc `0.682s`), bản vá `43ab9dd9` (`exynos_pm_ops.valid = exynos_pm_valid` trong `drivers/soc/samsung/exynos-pm.c`), và bản vá `7715ef24` (giữ `dev->state_saved = TRUE` trong `dhdpcie_suspend_dev`)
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
- Xuất thẳng bản phát hành Pre-Release bằng `gh release create` (tag `build-<run_number>`) đính kèm `HeroGrace-herolte-AnyKernel3.zip` (và `Ambatukam-Next.apk` khi job `build-manager-apk` chạy).
- Lưu ý: `Source code (zip)` và `Source code (tar.gz)` là mã nguồn tự động của GitHub Release, không dùng để flash.
