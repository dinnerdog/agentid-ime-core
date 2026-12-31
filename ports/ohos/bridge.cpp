#include "napi/native_api.h"
#include "aid25.h"
#include <onnxruntime_c_api.h>
#include <cstring>
#include <memory>
static_assert(ORT_API_VERSION == 30, "Match the OHOS build of ONNX Runtime");
namespace {
struct Scope {
    std::unique_ptr<void, decltype(&aid25_close)> session{nullptr, aid25_close};
};
thread_local Scope scope;
struct Args {
    char op[12]{}, pin[520]{}, word[16]{}, left[64]{}, out[16]{};
    ~Args() {
        volatile unsigned char *p = reinterpret_cast<volatile unsigned char *>(this);
        for (size_t j = 0; j < sizeof(*this); ++j) p[j] = 0;
    }
};
template<size_t N> bool read(napi_env env, napi_value value, char (&buf)[N]) {
    size_t n=0;
    if (napi_get_value_string_utf8(env, value, nullptr, 0, &n)!=napi_ok || n>=N) return false;
    size_t copied=0;
    return napi_get_value_string_utf8(env, value, buf, N, &copied)==napi_ok &&
        n==copied && n==std::strlen(buf);
}
napi_value string(napi_env env, const char* s) {
    napi_value result=nullptr;
    napi_create_string_utf8(env,s,NAPI_AUTO_LENGTH,&result);
    return result;
}
napi_value invoke(napi_env env, napi_callback_info info) {
    Args p;
    napi_value v[4]{};
    size_t n=4;
    if(napi_get_cb_info(env,info,&n,v,nullptr,nullptr)!=napi_ok || n!=4 ||
        !read(env,v[0],p.op) || !read(env,v[1],p.pin) ||
        !read(env,v[2],p.word) || !read(env,v[3],p.left)) return string(env,"");
    if(!std::strcmp(p.op,"open")) {
        scope.session.reset();
        if (OrtGetApiBase()->GetApi(ORT_API_VERSION)) scope.session.reset(aid25_open(p.pin));
        return string(env, scope.session ? "ok" : "");
    }
    auto s=scope.session.get();
    if(!s) return string(env,"");
    if(!std::strcmp(p.op,"close")) scope.session.reset();
    else if(!std::strcmp(p.op,"reset")) aid25_reset(s);
    else if(!std::strcmp(p.op,"undo")) aid25_undo(s);
    else if(!std::strcmp(p.op,"step")) aid25_step(s);
    else if(!std::strcmp(p.op,"tap")) aid25_tap(s,p.pin,p.word,p.left);
    else if(!std::strcmp(p.op,"hint") && aid25_hint(s,p.pin,p.left,p.out)==1)
        return string(env,p.out);
    return string(env,"");
}
napi_value init(napi_env env, napi_value exports) {
    napi_property_descriptor props[]={{"invoke",nullptr,invoke,nullptr,nullptr,nullptr,napi_default,nullptr}};
    napi_define_properties(env,exports,1,props);
    return exports;
}
napi_module module={1,0,nullptr,init,"agent25",nullptr,{nullptr}};
}
extern "C" __attribute__((constructor)) void registerAgentID() { napi_module_register(&module); }

