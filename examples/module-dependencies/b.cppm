export module b;

import <cstdio>;

template<typename T>
concept floatlike = requires (T t) { static_cast<float>(t); };

export namespace io
{
    void print(floatlike auto x)
    {
        std::fprintf(stdout, "%f\n", static_cast<float>(x));
    }
}
