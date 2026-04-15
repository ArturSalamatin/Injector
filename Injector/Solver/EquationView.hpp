/**
 * @file EquationView.hpp
 * @brief Вспомогательные типы и базовые классы для сборки разреженной СЛАУ методом контрольных объёмов.
 * @details Содержит: псевдонимы для разреженной матрицы и контейнера триплетов;
 *          структуры-заглушки EmptyConvectionField и EmptyJT; шаблонный EquationView
 *          для применения граничных условий к отдельной строке матрицы;
 *          BaseSolverData — базовое хранилище матрицы и правой части;
 *          BaseNonlinearSolver — базовый нелинейный решатель с историей состояний.
 */

#pragma once

#include <cassert>
#include <vector>

#include <Eigen/SparseCore>
#include <Eigen/SparseLU>

#include <Injector/Grids/Defines.h>
#include <Injector/Solver/State2D.hpp>

namespace GPN
{
    namespace EqSolver
    {
        /** @brief Тип разреженной матрицы СЛАУ (формат CSC Eigen). */
        using SpMatrix = Eigen::SparseMatrix<RealType>;
        /** @brief Контейнер триплетов (строка, столбец, значение) для построения разреженной матрицы. */
        using TripletContainer = std::vector<Eigen::Triplet<RealType, ptrdiff_t>>;

        /**
         * @brief Тег-заглушка для отсутствующего поля конвекции.
         * @details Используется в шаблонных параметрах солверов, когда конвективный перенос не учитывается.
         */
        struct EmptyConvectionField
        {
        };

        /**
         * @brief Заглушка эффекта Джоуля–Томсона для сценариев без JT-коррекции.
         * @details Возвращает нулевое поле размера rows x cols при вызове values().
         *          Применяется через std::conditional_t вместо реального JT-поля.
         */
        struct EmptyJT
        {
            /**
             * @brief Конструктор заглушки.
             * @param rows Число строк поля (по первой координате сетки).
             * @param cols Число столбцов поля (по второй координате сетки).
             */
            EmptyJT(const ptrdiff_t rows, const ptrdiff_t cols)
                : rows{rows}, cols{cols} {}
            /**
             * @brief Ничего не делает (заглушка инициализации для нового шага по времени).
             * @param tau Шаг по времени (не используется).
             */
            void init([[maybe_unused]] const RealType tau) {}
            /**
             * @brief Возвращает нулевое поле поправки Джоуля–Томсона.
             * @return GridNodeValues2D нулевой матрицы размера rows x cols.
             */
            GridNodeValues2D values() const
            {
                return GridNodeValues2D::Zero(rows, cols);
            }
        private:
            /** @brief Число строк поля. */
            ptrdiff_t rows;
            /** @brief Число столбцов поля. */
            ptrdiff_t cols;
        };

        /**
         * @brief Представление одной строки разреженной матрицы СЛАУ для применения граничных условий.
         * @details Хранит ссылки на глобальную матрицу A, элемент правой части rhs(diag_id)
         *          и индексы соседних узлов. Предоставляет методы set_type_I, add_rhs_type_II, set_type_III.
         * @tparam Coefs_t Тип контейнера индексов соседних узлов (например, std::array<ptrdiff_t, N>).
         */
        template <typename Coefs_t>
        struct EquationView
        {
            /** @brief Тип разреженной матрицы СЛАУ. */
            using Matrix_t = Eigen::SparseMatrix<RealType>;

            /**
             * @brief Конструктор представления строки уравнения.
             * @param A Глобальная разреженная матрица системы.
             * @param rhs Элемент вектора правой части, соответствующий данному контрольному объёму.
             * @param diag_id Глобальный линейный индекс узла (диагональный элемент строки).
             * @param neib_ids Контейнер глобальных индексов соседних узлов.
             */
            EquationView(Matrix_t &A,
                         RealType &rhs,
                         const ptrdiff_t diag_id,
                         const Coefs_t &neib_ids)
                : matrix{A}, rhs{rhs},
                  diag_id{diag_id},
                  neib_ids{neib_ids}
            {
                assert(matrix.cols() > 1ll);
                for (const auto id : neib_ids)
                {
                    assert(id >= 0ll);
                    assert(id < matrix.cols() * matrix.cols());
                }
            }

            /** @brief Ссылка на глобальную матрицу СЛАУ. */
            Matrix_t &matrix;
            /** @brief Ссылка на элемент вектора правой части для данного контрольного объёма. */
            RealType &rhs;
            /** @brief Глобальный линейный индекс текущего узла (положение диагонального элемента). */
            const ptrdiff_t diag_id;
            /** @brief Глобальные линейные индексы соседних узлов, входящих в строку уравнения. */
            const Coefs_t &neib_ids;

            /**
             * @brief Применяет граничное условие I рода (Дирихле) к строке матрицы.
             * @details Устанавливает диагональный элемент = desc.factor, все соседние элементы = 0,
             *          правую часть = desc.value.
             * @param desc Описатель граничного условия с полями value и factor.
             */
            void set_type_I(const auto desc)
            {
                // set diagonal value = 1.0
                matrix.coeffRef(diag_id, diag_id) = desc.factor;
                // set non-diagonal values = 0.0
                for (const auto id : neib_ids)
                    matrix.coeffRef(diag_id, id) = 0.0;
                //  set rhs = val to satisfy: 1.0*T = val
                rhs = desc.value;
            }
            /**
             * @brief Добавляет вклад граничного условия II рода (Неймана) в правую часть.
             * @details Не изменяет строку матрицы, если ранее было применено условие I рода.
             *          Прибавляет desc.value к правой части и desc.factor к диагональному элементу.
             * @param desc Описатель граничного условия с полями value и factor.
             */
            void add_rhs_type_II(const auto desc)
            {
                // add the given flux to the rhs,
                // if type_I BC was not applied
                // from the other face
                if (is_type_I() == false)
                {
                    rhs += desc.value;
                    // also take into account possible variation of BC for Jacobi matrix
                    matrix.coeffRef(diag_id, diag_id) += desc.factor;
                }
            }
            /**
             * @brief Применяет граничное условие III рода (Робена) к строке матрицы.
             * @details Прибавляет desc.value * desc.factor к правой части и desc.factor к диагональному элементу.
             * @param desc Описатель граничного условия с полями value и factor.
             */
            void set_type_III(const auto desc)
            {
                if (is_type_I() == false)
                {
                    rhs += desc.value * desc.factor;
                    matrix.coeffRef(diag_id, diag_id) += desc.factor;
                }
            }

        protected:
            /**
             * @brief Проверяет, применено ли к данной строке граничное условие I рода.
             * @return true, если диагональный элемент равен 1.0 и все соседние элементы строки равны 0.
             */
            bool is_type_I() const
            { // type I BC in the row, if main_diag == 1.0, and other cols == 0.0
                bool flag{matrix.coeffRef(diag_id, diag_id) == 1.0};
                for (const auto id : neib_ids)
                    flag = flag && (matrix.coeffRef(diag_id, id) == 0.0);
                return flag;
            }
        };

        /**
         * @brief Базовый класс, выделяющий память для матрицы и правой части СЛАУ.
         * @details Хранит разреженную матрицу A, вектор правой части rhs и вектор
         *          начального приближения overall_guess. Размер СЛАУ A_size может быть
         *          больше field_size, если граничные условия вводят дополнительные неизвестные.
         */
        struct BaseSolverData
        {
            /** @brief Тип вектора правой части СЛАУ. */
            using RHS_t = Eigen::VectorX<RealType>;

            /**
             * @brief Конструктор: выделяет память и инициализирует начальное приближение.
             * @param guess Начальное поле неизвестных (двумерный массив).
             * @param A_size Полный размер СЛАУ (включая дополнительные неизвестные граничных условий).
             * @param first_coord_size Число узлов по первой координате сетки.
             * @param second_coord_size Число узлов по второй координате сетки.
             */
            BaseSolverData(
                const GridNodeValues2D &guess,
                const std::ptrdiff_t A_size,
                const std::ptrdiff_t first_coord_size,
                const std::ptrdiff_t second_coord_size)
                : first_coord_size{first_coord_size},
                  second_coord_size{second_coord_size},
                  overall_guess(A_size), // takes into account the entire vector of unknowns
                  A_size{A_size},
                  field_size{first_coord_size * second_coord_size},
                  rhs(A_size)
            {
                assert(A_size >= field_size);
                overall_guess.head(field_size) = guess.reshaped().matrix();
                rhs.fill(0.0);
            }

            /** @brief Глобальная разреженная матрица СЛАУ размера A_size x A_size. */
            Eigen::SparseMatrix<RealType> A;
            /** @brief Вектор правой части СЛАУ размера A_size. */
            RHS_t rhs;

        protected:
            /**
             * @brief Вектор всех неизвестных задачи.
             * @details Первые field_size элементов соответствуют полю T или P на сетке.
             *          Оставшиеся элементы — дополнительные неизвестные, вводимые граничными условиями
             *          (например, забойное давление при управлении по расходу).
             */
            Eigen::VectorXd overall_guess;
            /** @brief Полный размер СЛАУ (поле + возможные дополнительные неизвестные). */
            const std::ptrdiff_t A_size;
            /** @brief Число узлов расчётного поля (first_coord_size * second_coord_size). */
            const std::ptrdiff_t field_size;
            /** @brief Число узлов по первой (вертикальной) координате сетки. */
            const std::ptrdiff_t first_coord_size;
            /** @brief Число узлов по второй (радиальной) координате сетки. */
            const std::ptrdiff_t second_coord_size;
        };


        /**
         * @brief Базовый нелинейный решатель с хранением истории состояний.
         * @details Наследует BaseSolverData и добавляет: текущее состояние поля,
         *          историю состояний и моментов времени, метод решения линейной подзадачи (SparseLU),
         *          метод применения граничных условий к глобальной матрице и правой части.
         */
        struct BaseNonlinearSolver : public BaseSolverData
        {
            /** @brief Псевдоним для удобства наследования. */
            using Base = BaseNonlinearSolver;
            /** @brief Тип отображения (Eigen::Map) двумерного поля поверх одномерного буфера. */
            using Map_t = Eigen::Map<GridNodeValues2D>;

            /**
             * @brief Конструктор базового нелинейного решателя.
             * @param guess Начальное приближение поля неизвестных.
             * @param A_size Полный размер СЛАУ.
             * @param first_coord_size Число узлов по первой координате.
             * @param second_coord_size Число узлов по второй координате.
             * @param current_moment Начальный момент времени интегрирования.
             */
            BaseNonlinearSolver(
                const GridNodeValues2D &guess,
                const std::ptrdiff_t A_size,
                const std::ptrdiff_t first_coord_size,
                const std::ptrdiff_t second_coord_size,
                const RealType current_moment)
                : BaseSolverData{guess, A_size, first_coord_size, second_coord_size},
                  states(), time_moments(),
                  state{State::State2D{guess}},
                  cur_time{current_moment},
                  guess{cMapGridNodeValues2D(this->overall_guess.data(), first_coord_size, second_coord_size)},
                  rhs_field{Map_t(this->rhs.data(), first_coord_size, second_coord_size)}
            {
                time_moments.reserve(10ull);
                states.reserve(10ull);
                save_state();
            }

            /**
             * @brief Решает текущую линейную СЛАУ методом SparseLU.
             * @return Вектор поправки (дельты) к текущему приближению.
             * @throws std::runtime_error если LU-разложение завершилось ошибкой.
             */
            const Eigen::VectorX<RealType> solve_linear_problem() const
            {
                // A.makeCompressed();
                Eigen::SparseLU<SpMatrix> lu;
                lu.analyzePattern(A); // this is common for every matrix A. Can be optimized
                lu.factorize(A);
                if (lu.info() != Eigen::Success)
                {
                    throw std::runtime_error("LU decomposition failed!");
                }
                const Eigen::VectorX<RealType> out{lu.solve(rhs)};
                assert(std::all_of(
                    out.cbegin(),
                    out.cend(),
                    [](const auto &v)
                    {
                        return !std::isnan(v) && !std::isinf(v);
                    }));

                return out;
            }

            /**
             * @brief Сохраняет текущее состояние поля и момент времени в историю.
             */
            void save_state()
            {
                time_moments.push_back(cur_time);
                states.emplace_back(state);
            }
            /**
             * @brief Возвращает текущее состояние поля неизвестных.
             * @return Константная ссылка на State2D.
             */
            const State::State2D &get_state() const
            {
                return state;
            }

            /** @brief Неизменяемое отображение текущего вектора неизвестных в виде двумерного поля. */
            const cMapGridNodeValues2D guess;
            /** @brief Изменяемое отображение вектора правой части в виде двумерного поля. */
            Map_t rhs_field;

        protected:
            /** @brief Текущий момент времени интегрирования. */
            double cur_time;

            /** @brief Текущее состояние поля неизвестных. */
            State::State2D state;
            /** @brief История сохранённых состояний поля. */
            std::vector<State::State2D> states;
            /** @brief Временные моменты, соответствующие сохранённым состояниям. */
            std::vector<RealType> time_moments;

        protected:
            /**
             * @brief Применяет граничные условия на всех четырёх сторонах расчётной области.
             * @details Обходит граничные узлы West, East, South, North и вызывает
             *          соответствующие методы объекта bc для каждой строки матрицы.
             * @param bc Объект граничных условий с методами set_west_val, set_east_val, set_south_val, set_north_val.
             * @param grid Указатель на расчётную сетку для вычисления линейных индексов узлов.
             */
            void applyBC(const auto &bc, const auto grid)
            {
                { // west face
                    const auto col{0ll};
                    {
                        auto row{0ll};
                        const auto l{grid->to_linear(row, col)};
                        const auto neibs{std::array<ptrdiff_t, 2ull>{l + 1, l + first_coord_size}};
                        EquationView view{
                            A, rhs(l),
                            l,
                            neibs};
                        bc.set_west_val(view, row);
                    }
                    for (auto row{1ll}; row < first_coord_size - 1ll; ++row)
                    {
                        const auto l{grid->to_linear(row, col)};
                        const auto neibs{std::array<ptrdiff_t, 3ull>{l - 1, l + 1, l + first_coord_size}};
                        EquationView view{
                            A, rhs(l),
                            l,
                            neibs};
                        bc.set_west_val(view, row);
                    }
                    {
                        auto row{first_coord_size - 1ll};
                        const auto l{grid->to_linear(row, col)};
                        const auto neibs{std::array<ptrdiff_t, 2ull>{l - 1, l + first_coord_size}};
                        EquationView view{
                            A, rhs(l),
                            l,
                            neibs};
                        bc.set_west_val(view, row);
                    }
                }
                { // east face
                    const auto col{second_coord_size - 1ll};
                    {
                        auto row{0ll};
                        const auto l{grid->to_linear(row, col)};
                        const auto neibs{std::array<ptrdiff_t, 2ull>{l + 1, l - first_coord_size}};
                        EquationView view{
                            A, rhs(l),
                            l,
                            neibs};
                        bc.set_east_val(view, row);
                    }
                    for (auto row{1ll}; row < first_coord_size - 1ll; ++row)
                    {
                        const auto l{grid->to_linear(row, col)};
                        const auto neibs{std::array<ptrdiff_t, 3ull>{l - 1, l + 1, l - first_coord_size}};
                        EquationView view{
                            A, rhs(l),
                            l,
                            neibs};
                        bc.set_east_val(view, row);
                    }
                    {
                        auto row{first_coord_size - 1ll};
                        const auto l{grid->to_linear(row, col)};
                        const auto neibs{std::array<ptrdiff_t, 2ull>{l - 1, l - first_coord_size}};
                        EquationView view{
                            A, rhs(l),
                            l,
                            neibs};
                        bc.set_east_val(view, row);
                    }
                }

                { // south face
                    const auto row{0ll};
                    {
                        const auto col{0ll};
                        const auto l{grid->to_linear(row, col)};
                        const auto neib{std::array<ptrdiff_t, 2ll>{l + 1, l + first_coord_size}};
                        EquationView view{
                            A, rhs(l),
                            l,
                            neib};
                        bc.set_south_val(view, col);
                    }
                    for (auto col{1ll}; col < second_coord_size - 1ll; ++col)
                    {
                        const auto l{grid->to_linear(row, col)};
                        const auto neib{std::array<ptrdiff_t, 3ll>{l - first_coord_size, l + 1, l + first_coord_size}};
                        EquationView view{
                            A, rhs(l),
                            l,
                            neib};
                        bc.set_south_val(view, col);
                    }
                    {
                        const auto col{second_coord_size - 1ll};
                        const auto l{grid->to_linear(row, col)};
                        const auto neib{std::array<ptrdiff_t, 2ll>{l - first_coord_size, l + 1}};

                        EquationView view{
                            A, rhs(l),
                            l,
                            neib};
                        bc.set_south_val(view, col);
                    }
                }
                { // north face
                    const auto row{first_coord_size - 1ll};
                    {
                        const auto col{0ll};
                        const auto l{grid->to_linear(row, col)};
                        const auto neib{std::array<ptrdiff_t, 2ll>{l - 1, l + first_coord_size}};
                        EquationView view{
                            A, rhs(l),
                            l,
                            neib};
                        bc.set_north_val(view, col);
                    }
                    for (auto col{1ll}; col < second_coord_size - 1ll; ++col)
                    {
                        const auto l{grid->to_linear(row, col)};
                        const auto neib{std::array<ptrdiff_t, 3ll>{l - first_coord_size, l - 1, l + first_coord_size}};
                        EquationView view{
                            A, rhs(l),
                            l,
                            neib};
                        bc.set_north_val(view, col);
                    }
                    {
                        const auto col{second_coord_size - 1ll};
                        const auto l{grid->to_linear(row, col)};
                        const auto neib{std::array<ptrdiff_t, 3ll>{l - first_coord_size, l - 1}};
                        EquationView view{
                            A, rhs(l),
                            l,
                            neib};
                        bc.set_north_val(view, col);
                    }
                }
            }
        };

    } // EqSolver
} // GPN
