/* Only for the build with mingw-w64's headers: they spell two calls of Direct3D that return a struct in another way than Microsoft's. */
#define WIDL_EXPLICIT_AGGREGATE_RETURNS
#include <windows.h>
#include <d3d12.h>
#undef ID3D12DescriptorHeap_GetCPUDescriptorHandleForHeapStart
#undef ID3D12DescriptorHeap_GetGPUDescriptorHandleForHeapStart
#define ID3D12DescriptorHeap_GetCPUDescriptorHandleForHeapStart(This, Out) ((This)->lpVtbl->GetCPUDescriptorHandleForHeapStart((This), (Out)))
#define ID3D12DescriptorHeap_GetGPUDescriptorHandleForHeapStart(This, Out) ((This)->lpVtbl->GetGPUDescriptorHandleForHeapStart((This), (Out)))
