// SPDX-FileCopyrightText: 2021 David Andrs <andrsd@gmail.com>
// SPDX-License-Identifier: MIT

#pragma once

#include "godzilla/Problem.h"
#include "godzilla/RestartInterface.h"
#include "godzilla/Vector.h"
#include "godzilla/Matrix.h"
#include "godzilla/Preconditioner.h"
#include "godzilla/SNESolver.h"
#include "godzilla/String.h"
#include "godzilla/Delegate.h"

namespace godzilla {

/// Nonlinear problem
///
class NonlinearProblem : public Problem, public RestartInterface {
public:
    explicit NonlinearProblem(const Parameters & pars);

    void create() override;

    /// Set initial guess
    void set_initial_guess();

    void run() override;

    void write_restart_file(RestartFile & file) const override;
    void read_restart_file(const RestartFile & file) override;

    /// Sets an update member function that is called at the beginning of each iteration of the
    /// nonlinear solve
    ///
    /// @tparam T C++ class type
    /// @param instance Instance of class T
    /// @param method Member function in class T
    template <class T>
    void
    set_update(Ref<T> instance, void (T::*method)(Int))
    {
        this->update_delegate_.bind(instance, method);
        if (!this->snes_.is_null())
            this->snes_.set_update(invoke_update_delegate);
    }

    /// Sets an update member function that is called at the beginning of each iteration of the
    /// nonlinear solve
    ///
    /// @tparam T C++ class type
    /// @param instance Instance of class T
    /// @param method Member function in class T
    template <class T>
    void
    set_update(Ref<T> instance, void (T::*method)(Int) const)
    {
        this->update_delegate_.bind(instance, method);
        if (!this->snes_.is_null())
            this->snes_.set_update(invoke_update_delegate);
    }

    /// Sets an update function or callable that is called at the beginning of each iteration of the
    /// nonlinear solve
    ///
    /// @tparam F Callable type
    /// @param f Callable object
    template <typename F>
    void
    set_update(F && f)
    {
        this->update_delegate_.bind(std::forward<F>(f));
        if (!this->snes_.is_null())
            this->snes_.set_update(invoke_update_delegate);
    }

    /// Get underlying non-linear solver
    const SNESolver & get_snes() const;

    SNESolver & get_snes();

    /// Get underlying KSP
    const KrylovSolver & get_ksp() const;

    KrylovSolver & get_ksp();

    /// Set KSP operators
    void set_ksp_operators(const Matrix & A, const Matrix & B);

    /// Get Jacobian matrix
    const Matrix & get_jacobian() const;

    Matrix & get_jacobian();

    /// true if solve converged, otherwise false
    bool converged();

    /// Use matrix free finite difference matrix vector products to apply the Jacobian
    ///
    /// @param mf_operator use matrix-free only the A matrix
    /// @param mf use matrix-free for both the A and P matrices
    void set_use_matrix_free(bool mf_operator, bool mf);

    /// Solve the problem
    void solve();

protected:
    /// Set residual vector
    void set_residual_vector(const Vector & f);

    /// Set Jacobian matrix
    void set_jacobian_matrix(const Matrix & J);

    /// Initialize the problem
    virtual void init();

    /// Allocate Jacobian/residual objects
    void allocate_objects() override;

    /// Set up computation of residual and Jacobian callbacks
    virtual void set_up_callbacks();

    /// Set up monitors
    virtual void set_up_monitors();

    /// Set up solve type
    virtual void set_up_solve_type();

    /// SNES monitor
    void snes_monitor(Int it, Real norm);

    /// KSP monitor
    void ksp_monitor(Int it, Real rnorm);

    /// Nonlinear solver connverged reason view
    void snes_converged_reason_view();

    /// Linear solver converged reason view
    void ksp_converged_reason_view();

    /// Set residual evaluation function
    ///
    /// @tparam T C++ class type
    /// @param instance Instance of class T
    /// @param method Member function in class T to compute residual
    template <class T>
    void
    set_function(Ref<T> instance, void (T::*method)(const Vector &, Vector &))
    {
        this->snes_.set_function(this->r_, instance, method);
    }

    /// Set Jacobian evaluation function
    ///
    /// @tparam T C++ class type
    /// @param instance Instance of class T
    /// @param method Member function in class T to compute Jacobian
    template <class T>
    void
    set_jacobian(Ref<T> instance, void (T::*method)(const Vector &, Matrix &, Matrix &))
    {
        this->snes_.set_jacobian(this->J_, this->J_, instance, method);
    }

    ExecuteOnFlags
    default_execute_on(OutputTag) const override
    {
        return ExecuteOn::FINAL;
    }

    ExecuteOnFlags
    default_execute_on(PostprocessorTag) const override
    {
        return ExecuteOn::FINAL;
    }

private:
    /// Create a SNESolver
    virtual SNESolver create_sne_solver();

    /// Set up line search
    virtual void set_up_line_search();

    /// Set up solver parameters
    virtual void set_up_solver_parameters();

    /// Method for creating a preconditioner
    virtual Preconditioner create_preconditioner(PC pc);

    /// Method for setting matrix properties
    virtual void set_up_matrix_properties();

    /// Nonlinear solver
    SNESolver snes_;
    /// Linear solver
    KrylovSolver ksp_;
    /// Residual vector
    Vector r_;
    /// Jacobian matrix
    Matrix J_;
    /// Preconditioner
    Preconditioner pcond_;
    /// The type of line search to be used
    String line_search_type_;
    /// Relative convergence tolerance for the non-linear solver
    Real nl_rel_tol_;
    /// Absolute convergence tolerance for the non-linear solver
    Real nl_abs_tol_;
    /// Convergence tolerance in terms of the norm of the change in the solution between steps
    Real nl_step_tol_;
    /// Maximum number of iterations for the non-linear solver
    Int nl_max_iter_;
    /// Relative convergence tolerance for the linear solver
    Real lin_rel_tol_;
    /// Absolute convergence tolerance for the linear solver
    Real lin_abs_tol_;
    /// Maximum number of iterations for the linear solver
    Int lin_max_iter_;
    /// Method for updating before NL step
    Delegate<void(Int it)> update_delegate_;

public:
    static Parameters parameters();

private:
    static PetscErrorCode invoke_update_delegate(SNES snes, Int step);
};

} // namespace godzilla
