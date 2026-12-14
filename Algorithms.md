# Geometry notes

## From the mouse to the grid

The grid uses coordinates 0 through 19 along each axis, with y increasing downward like GLUT mouse input. For a window of width W and height H, the spacing s is min(W,H)/21. The first point is at ((W-19s)/2, (H-19s)/2). Thus the shorter side has 19 intervals plus one margin at each end. The inverse transform subtracts this origin and divides by s. The same scale on both axes keeps circles round. Resizing changes the transform while preserving the geometry.

## Which points represent a circle?

Imagine rounding every point along the circumference to its nearest lattice point, keeping ties. A lattice point wins exactly when the curve touches its closed unit square. At the grid edges we clip to the 400 available squares. This avoids projecting distant arcs onto an entire edge.

For a candidate point let x and y denote absolute offsets from the unsnapped center. The squared distances from that center to the closest and farthest locations of the square are

    low  = max(x-0.5, 0)^2 + max(y-0.5, 0)^2
    high = (x+0.5)^2 + (y+0.5)^2

The square contains a segment joining those locations. Distance varies continuously along it, so every squared distance in [low, high] occurs. Select the point if that interval contains the squared radius. Corner ties can select multiple adjacent points. The two bounds drawn in red use the minimum and maximum distances to the selected point centers, measured about the original center. They are concentric by construction. They can coincide, and a zero-radius bound has no visible circumference.

For example, a unit circle at (10,10) selects four axis neighbors and four diagonal neighbors. Its red radii are 1 and sqrt(2). The center itself fails because the farthest corner of its square is only sqrt(0.5) away.

| Method | Work | Visual tradeoff |
|---|---|---|
| Fixed radial tolerance | One grid scan | Half a step misses diagonal corner crossings. A larger constant overselects along axes. |
| Angular samples rounded to the nearest point | One operation per sample | Fixed angular steps leave gaps on large circles. Adaptive steps reduce gaps but can still miss a brief crossing. |
| Square intersection | One grid scan | Exact coverage with direction-dependent tolerance. Includes ties at boundaries. |

The chosen scan takes 400 tests on release, independent of the dragged radius. Preview needs only one distance calculation before drawing.

## Circle fitting

Subtract the centroid and divide by the root mean square distance from it. For normalized samples p and unknown center c, expand the implicit circle as p.p = 2 c.p + constant. Since the coordinates sum to zero, the constant drops out of the two slope equations. Solve the symmetric two-by-two system with matrix sum(p p^T) and right side sum(p (p.p)/2). A determinant small relative to squared trace signals near-collinearity.

For each proposed center the radius minimizing squared radial error is the mean distance. Substitute that value into the objective. The derivative of each residual is the unit vector from sample to center minus the mean of all such vectors. Use zero for the ambiguous direction at coincidence. A damped Gauss-Newton step solves the resulting two-variable system. Accept only improvements, increasing damping on rejection. Stop on small cost, small gain or after 48 trials. Restore the original units. Reject nonfinite values and radii above 1000 times the data scale, which behave like lines over the sample. This is a local least-squares estimate.

## Ellipse fitting

Use the same normalization. Every real ellipse can be scaled to quadratic trace 2. Write its equation as

    x² + y² + u(x²-y²) + 2vxy + 2dx + 2ey + f = 0.

Each sample supplies one linear equation for (u,v,d,e,f). Householder reflections triangularize the five columns and transform the right side, avoiding the squared condition number of the normal equations. Back substitution yields the least-squares coefficients. A small diagonal rejects underdetermined data.

Let Q have diagonal (1+u,1-u) and off-diagonal v. Its eigenvalues are 1 ± sqrt(u²+v²). Require the smaller to exceed 1e-8. Complete the square about c = -inverse(Q)(d,e). The level L = -f - (d,e).c must be positive. Divide L by each eigenvalue and take square roots for the semiaxes. The major axis angle is half atan2(-v,-u), in downward-positive screen coordinates. A circle permits any orientation. Restore scale and translation before drawing. The same 1000-scale cap applies to the major axis.

Both fits take linear time and storage in the number of samples with fixed iteration and matrix sizes. The ellipse objective is an algebraic residual. If its minimum is a hyperbola or parabola the program reports failure instead of displaying an unrelated ellipse.
