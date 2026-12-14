use core::panic::PanicInfo;

#[panic_handler]
fn panic(info: &PanicInfo) -> ! {
    // Panic diagnostics must remain visible even when ordinary logs are off.
    axlog::ax_println!("{}", info);
    axhal::misc::terminate()
}
