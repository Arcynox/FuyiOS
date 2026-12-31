// Proceso independiente. Los valores del flujo se pasan como datos, nunca como código.
#include <jsc/jsc.h>
#include <sys/resource.h>
#include <iostream>
#include <string>

int main() {
    rlimit cpu{5,6};
    if (setrlimit(RLIMIT_CPU,&cpu)) return 1;
    std::string source, name, value;
    if (!std::getline(std::cin,source,'\0') || source.size()>4096) return 1;
    g_autoptr(JSCContext) context=jsc_context_new();
    g_autoptr(JSCValue) vars=jsc_value_new_object(context,nullptr,nullptr);
    while (std::getline(std::cin,name,'\0')) {
        if (!std::getline(std::cin,value,'\0')) return 1;
        g_autoptr(JSCValue) v=jsc_value_new_string(context,value.c_str());
        jsc_value_object_set_property(vars,name.c_str(),v);
    }
    jsc_context_set_value(context,"datos",vars);
    g_autoptr(JSCValue) result=jsc_context_evaluate(context,source.c_str(),source.size());
    if (jsc_context_get_exception(context)) return 1;
    g_autofree char *out=jsc_value_to_string(result);
    if (!out || jsc_context_get_exception(context) || strlen(out)>65536) return 1;
    std::cout<<out;
}
