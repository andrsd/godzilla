#include "gmock/gmock.h"
#include "GodzillaApp_test.h"
#include "godzilla/MeshFactory.h"
#include "godzilla/LineMesh.h"
#include "godzilla/UnstructuredMesh.h"
#include "godzilla/NonlinearProblem.h"
#include "godzilla/RestartOutput.h"
#include "godzilla/RestartFile.h"
#include "petscvec.h"
#include "petscdmplex.h"

using namespace godzilla;

namespace {

class G1DTestNonlinearProblem : public NonlinearProblem {
public:
    explicit G1DTestNonlinearProblem(const Parameters & pars);
    ~G1DTestNonlinearProblem() override;
    void create() override;

protected:
    void set_up_callbacks() override;
    void compute_residual(const Vector & x, Vector & f);
    void compute_jacobian(const Vector & x, Matrix & J, Matrix & Jp);

    PetscSection s;
};

} // namespace

G1DTestNonlinearProblem::G1DTestNonlinearProblem(const Parameters & pars) :
    NonlinearProblem(pars),
    s(nullptr)
{
}

G1DTestNonlinearProblem::~G1DTestNonlinearProblem()
{
    PetscSectionDestroy(&this->s);
}

void
G1DTestNonlinearProblem::create()
{
    Int nc[1] = { 1 };
    Int n_dofs[2] = { 1, 0 };
    auto dm = get_dm();
    DMSetNumFields(dm, 1);
    DMPlexCreateSection(dm, nullptr, nc, n_dofs, 0, nullptr, nullptr, nullptr, nullptr, &this->s);
    DMSetLocalSection(dm, this->s);
    NonlinearProblem::create();
}

void
G1DTestNonlinearProblem::set_up_callbacks()
{
    set_function(ref(*this), &G1DTestNonlinearProblem::compute_residual);
    set_jacobian(ref(*this), &G1DTestNonlinearProblem::compute_jacobian);
}

void
G1DTestNonlinearProblem::compute_residual(const Vector & x, Vector & f)
{
    std::vector<Int> ix = { 0, 1 };
    std::vector<Scalar> y(2);
    x.get_values(ix, y);
    f.set_values(std::vector<Int>({ 0, 1 }), { y[0] - 2, y[1] - 3 });
    f.assemble();
}

void
G1DTestNonlinearProblem::compute_jacobian(const Vector &, Matrix & J, Matrix &)
{
    J.set_value(0, 0, 1.);
    J.set_value(1, 1, 1.);
    J.assemble();
}

//

TEST(NonlinearProblemTest, initial_guess)
{
    TestApp app;

    auto mesh_pars = app.make_parameters<LineMesh>();
    mesh_pars.set<Int>("nx", 1);
    auto mesh = MeshFactory::create<LineMesh>(mesh_pars);

    auto prob_pars = app.make_parameters<G1DTestNonlinearProblem>();
    prob_pars.set<Ref<Mesh>>("mesh", ref(*mesh));
    G1DTestNonlinearProblem prob(prob_pars);
    prob.create();
    prob.set_initial_guess();

    auto x = prob.get_solution_vector();
    Real l2_norm = 0;
    VecNorm(x, NORM_2, &l2_norm);
    EXPECT_DOUBLE_EQ(l2_norm, 0.);
}

TEST(NonlinearProblemTest, solve)
{
    TestApp app;

    auto mesh_pars = app.make_parameters<LineMesh>();
    mesh_pars.set<Int>("nx", 1);
    auto mesh = MeshFactory::create<LineMesh>(mesh_pars);

    auto prob_pars = app.make_parameters<G1DTestNonlinearProblem>();
    prob_pars.set<Ref<Mesh>>("mesh", ref(*mesh));
    G1DTestNonlinearProblem prob(prob_pars);

    prob.create();
    prob.run();

    bool conv = prob.converged();
    EXPECT_EQ(conv, true);

    auto x = prob.get_solution_vector();
    EXPECT_DOUBLE_EQ(x(0), 2.);
    EXPECT_DOUBLE_EQ(x(1), 3.);

    auto J = prob.get_jacobian();
    EXPECT_EQ(J(0, 0), 1.);
    EXPECT_EQ(J(0, 1), 0.);
    EXPECT_EQ(J(1, 0), 0.);
    EXPECT_EQ(J(1, 1), 1.);
}

TEST(NonlinearProblemTest, run)
{
    class MockNonlinearProblem : public NonlinearProblem {
    public:
        explicit MockNonlinearProblem(const Parameters & pars) : NonlinearProblem(pars) {}

        void
        compute_residual(const Vector &, Vector & f)
        {
            f.zero();
            this->compute_residual_called = true;
        }

        void
        compute_jacobian(const Vector &, Matrix &, Matrix &)
        {
            this->compute_jacobian_called = true;
        }

        void
        set_up_callbacks()
        {
            set_function(ref(*this), &MockNonlinearProblem::compute_residual);
            set_jacobian(ref(*this), &MockNonlinearProblem::compute_jacobian);
        }

        bool compute_residual_called = false;
        bool compute_jacobian_called = false;
    };

    TestApp app;

    auto mesh_pars = app.make_parameters<LineMesh>();
    mesh_pars.set<Int>("nx", 1);
    auto mesh = MeshFactory::create<LineMesh>(mesh_pars);

    auto prob_pars = app.make_parameters<NonlinearProblem>();
    prob_pars.set<Ref<Mesh>>("mesh", ref(*mesh));
    MockNonlinearProblem prob(prob_pars);
    prob.create();

    prob.run();
    EXPECT_TRUE(prob.compute_residual_called);
    EXPECT_FALSE(prob.compute_jacobian_called);
}

TEST(NonlinearProblemTest, line_search_type)
{
    class MockNonlinearProblem : public NonlinearProblem {
    public:
        explicit MockNonlinearProblem(const Parameters & pars) : NonlinearProblem(pars) {}

        SNESolver
        get_snes()
        {
            return NonlinearProblem::get_snes();
        }
    };

    TestApp app;

    auto mesh_pars = app.make_parameters<LineMesh>();
    mesh_pars.set<Int>("nx", 1);
    auto mesh = MeshFactory::create<LineMesh>(mesh_pars);

#if PETSC_VERSION_GE(3, 24, 0)
    std::vector<String> ls_type = { "basic", "secant", "cp", "nleqerr", "shell" };
#else
    std::vector<String> ls_type = { "basic", "l2", "cp", "nleqerr", "shell" };
#endif
    for (auto & lst : ls_type) {
        auto prob_pars = app.make_parameters<NonlinearProblem>();
        prob_pars.set<Ref<Mesh>>("mesh", ref(*mesh));
        prob_pars.set<String>("line_search", lst);
        MockNonlinearProblem prob(prob_pars);
        prob.create();

        SNES snes = prob.get_snes();
        SNESLineSearch ls;
        SNESGetLineSearch(snes, &ls);
        SNESLineSearchType tp;
        SNESLineSearchGetType(ls, &tp);
        EXPECT_STREQ(tp, lst.c_str());
    }
}

TEST(NonlinearProblemTest, invalid_line_search_type)
{
    class MockNonlinearProblem : public NonlinearProblem {
    public:
        explicit MockNonlinearProblem(const Parameters & pars) : NonlinearProblem(pars) {}
    };

    TestApp app;

    auto mesh_pars = app.make_parameters<LineMesh>();
    mesh_pars.set<Int>("nx", 1);
    auto mesh = MeshFactory::create<LineMesh>(mesh_pars);

    auto prob_pars = app.make_parameters<NonlinearProblem>();
    prob_pars.set<Ref<Mesh>>("mesh", ref(*mesh));
    prob_pars.set<String>("line_search", "asdf");

    EXPECT_DEATH(MockNonlinearProblem prob(prob_pars), "The 'line_search' parameter can be either");
}

TEST(NonlinearProblemTest, restart_file)
{
    TestApp app;

    auto mesh_pars = app.make_parameters<LineMesh>();
    mesh_pars.set<Int>("nx", 1);
    auto mesh = MeshFactory::create<LineMesh>(mesh_pars);

    auto prob_pars = app.make_parameters<G1DTestNonlinearProblem>();
    prob_pars.set<Ref<Mesh>>("mesh", ref(*mesh));
    G1DTestNonlinearProblem prob(prob_pars);

    auto ro_pars = app.make_parameters<RestartOutput>();
    ro_pars.set<fs::path>("file", "nl");
    prob.add_output<RestartOutput>(ro_pars);

    prob.create();
    prob.run();

    {
        RestartFile f("nl.restart.h5", FileAccess::READ);
        auto v = Vector::create_seq(app.get_comm(), 2);
        f.read<Vector>("/", "sln", v);
        EXPECT_NEAR(v(0), 2, 1e-10);
        EXPECT_NEAR(v(1), 3, 1e-10);
    }
}

TEST(NonlinearProblemTest, set_update_member_fn)
{
    struct UpdateListener {
        std::vector<Int> steps;

        void
        update(Int step)
        {
            this->steps.push_back(step);
        }
    };

    TestApp app;

    auto mesh_pars = app.make_parameters<LineMesh>();
    mesh_pars.set<Int>("nx", 1);
    auto mesh = MeshFactory::create<LineMesh>(mesh_pars);

    auto prob_pars = app.make_parameters<G1DTestNonlinearProblem>();
    prob_pars.set<Ref<Mesh>>("mesh", ref(*mesh));
    G1DTestNonlinearProblem prob(prob_pars);

    UpdateListener listener;
    prob.set_update(ref(listener), &UpdateListener::update);

    prob.create();
    prob.run();

    EXPECT_GT(listener.steps.size(), 0);
    EXPECT_EQ(listener.steps[0], 0);
}

TEST(NonlinearProblemTest, set_update_lambda)
{
    TestApp app;

    auto mesh_pars = app.make_parameters<LineMesh>();
    mesh_pars.set<Int>("nx", 1);
    auto mesh = MeshFactory::create<LineMesh>(mesh_pars);

    auto prob_pars = app.make_parameters<G1DTestNonlinearProblem>();
    prob_pars.set<Ref<Mesh>>("mesh", ref(*mesh));
    G1DTestNonlinearProblem prob(prob_pars);

    std::vector<Int> steps;
    prob.set_update([&](Int step) { steps.push_back(step); });

    prob.create();
    prob.run();

    EXPECT_GT(steps.size(), 0);
    EXPECT_EQ(steps[0], 0);
}

TEST(NonlinearProblemTest, set_update_in_callbacks)
{
    class CallbackUpdateNLProblem : public G1DTestNonlinearProblem {
    public:
        explicit CallbackUpdateNLProblem(const Parameters & pars) : G1DTestNonlinearProblem(pars) {}

        void
        set_up_callbacks() override
        {
            G1DTestNonlinearProblem::set_up_callbacks();
            set_update(ref(*this), &CallbackUpdateNLProblem::my_update);
        }

        void
        my_update(Int step)
        {
            this->update_steps.push_back(step);
        }

        std::vector<Int> update_steps;
    };

    TestApp app;

    auto mesh_pars = app.make_parameters<LineMesh>();
    mesh_pars.set<Int>("nx", 1);
    auto mesh = MeshFactory::create<LineMesh>(mesh_pars);

    auto prob_pars = app.make_parameters<G1DTestNonlinearProblem>();
    prob_pars.set<Ref<Mesh>>("mesh", ref(*mesh));
    CallbackUpdateNLProblem prob(prob_pars);

    prob.create();
    prob.run();

    EXPECT_GT(prob.update_steps.size(), 0);
    EXPECT_EQ(prob.update_steps[0], 0);
}
