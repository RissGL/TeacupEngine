//
// Created by 30205 on 2026/12/17.
//

#ifndef TEACUPENGINE_SPARSESET_H
#define TEACUPENGINE_SPARSESET_H
#include <array>
#include <limits>
#include <type_traits>
#include "Tcpch.h"
#include "Base.h"

namespace Teacup
{
    template <
        typename T,
        size_t PageSize,
        typename = std::enable_if_t<
            std::is_integral_v<T> &&
            std::is_unsigned_v<T> &&
            !std::is_same_v<T, bool>
        >
    >
    class SparseSet final
    {
    public:
        using Page = std::array<size_t, PageSize>;
        static_assert(PageSize > 0);
        static constexpr size_t Null =
            std::numeric_limits<size_t>::max();
        void Add(T t)
        {
            if (Contain(t))
                return;
            assure(t);
            density.push_back(t);
            index(t)=density.size()-1;
        }
        void Remove(T t)
        {
            if (!Contain(t)) return;

            const size_t idx = index(t);
            const T last = density.back();

            density[idx] = last;
            index(last) = idx;

            density.pop_back();
            index(t) = Null;
        }
        bool Contain(T t)
        {
            const size_t p = page(t);

            if (p >= sparse.size() || !sparse[p])
                return false;

            const size_t idx = index(t);

            return idx != Null &&
                   idx < density.size() &&
                   density[idx] == t;
        }

        void Clear()
        {
            density.clear();
            sparse.clear();
        }

        size_t Size() const
        {
            return density.size();
        }

        bool Empty() const
        {
            return density.empty();
        }

        auto begin()
        {
            return density.begin();
        }
        auto end()
        {
            return density.end();
        }
        auto begin() const
        {
            return density.begin();
        }
        auto end() const
        {
            return density.end();
        }
    private:
        std::vector<T> density;
        std::vector<UniPtr<Page>> sparse;

        static constexpr size_t page(T t)
        {
            return static_cast<size_t>(t) / PageSize;
        }

        static constexpr size_t offset(T t)
        {
            return static_cast<size_t>(t) % PageSize;
        }

        auto& index(T t)
        {
            return (*sparse[page(t)])[offset(t)];
        }

        void assure(T t)
        {
            const size_t p = page(t);

            if (p >= sparse.size())
                sparse.resize(p + 1);

            if (!sparse[p])
            {
                sparse[p] = CreateUniPtr<Page>();
                sparse[p]->fill(Null);
            }
        }
    };
}

#endif //TEACUPENGINE_SPARSESET_H
