#include "gmock/gmock.h"
#include "GodzillaApp_test.h"
#include "godzilla/SNESolver.h"

using namespace godzilla;

namespace {

class TestNLProblem {
public:
    void
    compute_f(const Vector & x, Vector & f)
    {
        std::vector<Int> ix = { 0, 1 };
        std::vector<Scalar> y(2);
        x.get_values(ix, y);
        f.set_values(std::vector<Int>({ 0, 1 }), { y[0] - 2, y[1] - 3 });
        f.assemble();
    }

    void
    compute_jacobian(const Vector &, Matrix & J, Matrix &)
    {
        J.set_value(0, 0, 1.);
        J.set_value(1, 1, 1.);
        J.assemble();
    }
};

} // namespace

TEST(SNESolverTest, solver_cls)
{
    TestApp app;
    TestNLProblem prob;
    auto comm = app.get_comm();

    SNESolver snes;
    snes.create(comm);

    Vector r = Vector::create_seq(comm, 2);
    snes.set_function(r, ref(prob), &TestNLProblem::compute_f);

    Matrix J = Matrix::create_seq_aij(comm, 2, 2, 1);
    snes.set_jacobian(J, J, ref(prob), &TestNLProblem::compute_jacobian);

    Vector x = r.duplicate();
    snes.solve(x);

    std::vector<Real> vals(2);
    x.get_values({ 0, 1 }, vals);

    EXPECT_DOUBLE_EQ(vals[0], 2.);
    EXPECT_DOUBLE_EQ(vals[1], 3.);

    EXPECT_EQ(snes.get_iteration_number(), 1);
    EXPECT_EQ(snes.get_linear_solve_iterations(), 1);
}

TEST(SNESolverTest, mat_create_mf)
{
    TestApp app;
    TestNLProblem prob;
    auto comm = app.get_comm();

    SNESolver snes;
    snes.create(comm);

    Vector r = Vector::create_seq(comm, 2);
    snes.set_function(r, ref(prob), &TestNLProblem::compute_f);

    auto m = snes.mat_create_mf();
    EXPECT_EQ(m.get_type(), "mffd");
}

TEST(SNESolverTest, type)
{
    TestApp app;
    auto comm = app.get_comm();

    SNESolver snes;
    snes.create(comm);

    snes.set_type("newtontr");

    EXPECT_EQ(snes.get_type(), "newtontr");
}

namespace {

int snes_update_calls = 0;

PetscErrorCode
test_snes_update(SNES, Int)
{
    snes_update_calls++;
    return 0;
}

} // namespace

TEST(SNESolverTest, set_update)
{
    TestApp app;
    TestNLProblem prob;
    auto comm = app.get_comm();

    SNESolver snes;
    snes.create(comm);

    Vector r = Vector::create_seq(comm, 2);
    snes.set_function(r, ref(prob), &TestNLProblem::compute_f);

    Matrix J = Matrix::create_seq_aij(comm, 2, 2, 1);
    snes.set_jacobian(J, J, ref(prob), &TestNLProblem::compute_jacobian);

    snes_update_calls = 0;
    snes.set_update(test_snes_update);

    Vector x = r.duplicate();
    snes.solve(x);

    EXPECT_GT(snes_update_calls, 0);
}

TEST(SNESolverTest, get_solution_update)
{
    TestApp app;
    TestNLProblem prob;
    auto comm = app.get_comm();

    SNESolver snes;
    snes.create(comm);

    auto pre_update = snes.get_solution_update();
    EXPECT_TRUE(pre_update.is_null());

    Vector r = Vector::create_seq(comm, 2);
    snes.set_function(r, ref(prob), &TestNLProblem::compute_f);

    Matrix J = Matrix::create_seq_aij(comm, 2, 2, 1);
    snes.set_jacobian(J, J, ref(prob), &TestNLProblem::compute_jacobian);

    Vector x = r.duplicate();
    snes.solve(x);

    auto sln_update = snes.get_solution_update();
    EXPECT_FALSE(sln_update.is_null());
    EXPECT_EQ(sln_update.get_size(), 2);
}
