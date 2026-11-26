#ifndef SJTU_EXCEPTIONS_HPP
#define SJTU_EXCEPTIONS_HPP
#include <string>
namespace sjtu {
class exception {
protected:
    const std::string variant = "";
    std::string detail = "";
public:
    exception() = default;
    exception(const exception &) = default;
    virtual std::string what() { return variant + " " + detail; }
};
class index_out_of_bound : public exception {};
class runtime_error : public exception {};
class invalid_iterator : public exception {};
class container_is_empty : public exception {};
}
#endif
