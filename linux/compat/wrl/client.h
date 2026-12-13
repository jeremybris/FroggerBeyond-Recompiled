#pragma once
// Linux: gpu/ext.h names Direct3D 12 objects in the hooks only that renderer calls; here they are never made
namespace Microsoft::WRL {
template <class T>
class ComPtr {
public:
    ComPtr() = default;
    ComPtr(T* p) : p_(p) {}
    T* Get() const { return p_; }
    T* operator->() const { return p_; }
    explicit operator bool() const { return p_ != nullptr; }
    void Reset() { p_ = nullptr; }
    T** ReleaseAndGetAddressOf() { p_ = nullptr; return &p_; }
    T** GetAddressOf() { return &p_; }
private:
    T* p_ = nullptr;
};
}  // namespace Microsoft::WRL
