//a buffer large enough to store the largest type, allocate memory at the obj creation
// a index to point which type is currently active
// visit which maps the index with the active type

#include<iostream>
#include<type_traits>
#include<algorithm>
#include <new>  
using namespace std;


template<typename... Ts>
class MyVariant
{
    static_assert((is_trivially_destructible_v<Ts> && ...)); // for string types we need to destruct the object before assigning new value
    alignas(Ts...) unsigned char buf_[max({sizeof(Ts)...})];
    int index_ = -1; // Records which type is stored. -1 means empty. (The real std::variant instead starts by holding its first type.)

    // THis uses c++ 17 variadic templates fold expression and && short-circuit evaluation
    template<typename T>
    static constexpr int index_of()
    {
        int i=0;
        ((is_same_v<T, Ts>?false:(i++, true)) && ...);
        return i;
    }

    /*
    - Notice the difference:
    - sizeof(T) → size of a type in bytes.
    - sizeof...(Ts) → number of types in a parameter pack.
    */
    template<typename T, typename... Rest, class F>
    void visit_impl(F fun)
    {
        if(index_  == index_of<T>())
        {
            fun(*reinterpret_cast<T*>(buf_));
        } else if constexpr (sizeof...(Rest) > 0)
        {
            visit_impl<Rest...>(fun);
        }
    }

public:
    template<typename T> requires (is_same_v<T,Ts> || ...)
    void set(T value)
    {
        ::new (buf_) T(value);
        index_ = index_of<T>();
    }

    template<class F>
    void visit(F fun)
    {
        visit_impl<Ts...>(fun);
    }
};

int main()
{
    auto lambda = [](auto x){cout<<x<<endl;};
    MyVariant<int, char, double>v;
    v.set(10);
    v.visit(lambda);

    v.set(899.89);
    v.visit(lambda);

    v.set('n');
    v.visit(lambda);
}



/*

// To support non trivial types like string 

template<typename T, typename... Rest>
void destroy_impl()
{
    if(index_ == index_of<T>())
    {
        std::launder(reinterpret_cast<T*>(buf_))->~T();
    }
    else if constexpr(sizeof...(Rest) > 0)
    {
        destroy_impl<Rest...>();
    }
}

template<typename T>
requires (is_same_v<T, Ts> || ...)
void set(T value)
{
    if(index_ != -1)
        destroy_impl<Ts...>();

    ::new (buf_) T(std::move(value));

    index_ = index_of<T>();
}
*/