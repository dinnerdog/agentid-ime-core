#pragma once
#include <filesystem>
#include <stdexcept>
#include <vector>
#include <fstream>
#include <utility>
#if !defined(_WIN32)
#include <sys/mman.h>
#include <fcntl.h>
#include <unistd.h>
#endif
// Keep immutable weights and indices file-backed in keyboard processes.
template<typename T> class Mapped25 {
#if defined(_WIN32)
    std::vector<T> buffer;
#else
    void *base=MAP_FAILED;
#endif
    size_t count=0;
public:
    Mapped25()=default;
    Mapped25(const Mapped25&)=delete;
    Mapped25& operator=(const Mapped25&)=delete;
    explicit Mapped25(const std::filesystem::path& file){open(file);}
    void open(const std::filesystem::path& file){
        auto bytes=std::filesystem::file_size(file);
        if(count||!bytes||bytes>180*1024*1024||bytes%sizeof(T))throw std::runtime_error("invalid asset");
#if defined(_WIN32)
        buffer.resize(size_t(bytes/sizeof(T)));
        std::ifstream f(file,std::ios::binary);
        if(!f.read(reinterpret_cast<char*>(buffer.data()),bytes))throw std::runtime_error("asset read");
#else
        int fd=::open(file.c_str(),O_RDONLY|O_CLOEXEC);
        if(fd<0)throw std::runtime_error("asset open");
        base=::mmap(nullptr,bytes,PROT_READ,MAP_PRIVATE,fd,0);
        ::close(fd);
        if(base==MAP_FAILED)throw std::runtime_error("asset map");
#endif
        count=size_t(bytes/sizeof(T));
    }
    ~Mapped25(){
#if !defined(_WIN32)
        if(base!=MAP_FAILED)::munmap(base,count*sizeof(T));
#endif
    }
    const T* data()const{
#if defined(_WIN32)
        return buffer.data();
#else
        return static_cast<const T*>(base);
#endif
    }
    size_t size()const{return count;}
    const T* begin()const{return data();}
    const T* end()const{return data()+count;}
    const T& operator[](size_t n)const{return data()[n];}
};
