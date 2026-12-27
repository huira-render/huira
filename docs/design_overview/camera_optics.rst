==========================
Precomputing Camera Optics
==========================

TLDR: A camera precomputes what it needs when it is first needed (keeping setters cheap).  This is done automatically during the first render, however you can call ``precompute()`` manually once the camera is set up, so that the first render is not slower than the rest.


What is precomputed
-------------------

Some of a camera's optics are applied with tables derived from its settings (see :doc:`psf_model` for the PSF they hold).  Building them can take a second or two.  Each is built from the settings it depends on, and rebuilt only when one of those changes:

.. list-table::
   :header-rows: 1
   :widths: 24 32 44

   * - Table
     - Used for
     - Depends on
   * - The PSF's tables
     - Unresolved sources with the aperture's diffraction pattern and scattered light
     - The focal length, pixel pitch, aperture (f-stop), scattered light, diffraction, and depth-of-field
   * - A set PSF's grid
     - Unresolved sources
     - The PSF set with ``set_psf()`` or ``set_measured_psf()``, the pixels' shape, and a star's blur
   * - Tables and grids for depth-of-field
     - Unresolved objects at a range whose defocus differs from a star's
     - The object's depth
   * - The convolution of resolved bodies
     - Convolving PSF with the entire resolved rendered image
     - The PSF's tables in focus, a set PSF's grid, and the resolution
   * - Pixel geometry
     - Tracing rays through the pixels, and converting radiance to the power each pixel receives
     - The focal length, sensor (resolution and pitch), intrinsics, distortion, pixel convention and axis convention
   * - View frustum
     - Culling unresolved sources and geometry outside the view
     - Pixel geometry (computed prior)

Getters never build the per-pixel tables, and give the same values whether they have been built or not (so for example, ``cast_ray()`` computes its ray directly).  An exception is that ``in_fov()``, ``try_project_point()`` and ``view_frustum()`` build the frustum, which takes only the image's boundary, when first called after a change.


Usage
-----

C++:

.. code-block:: cpp

    camera_model.set_focal_length(50_mm);
    camera_model.set_fstop(8.f);
    camera_model.precompute(); // the diffraction tables (the default PSF) are built here

    renderer.render(scene_view, frame_buffer); // no building here

Python:

.. code-block:: python

    camera_model.set_focal_length(mm(50))
    camera_model.set_fstop(8)
    camera_model.precompute()  # the diffraction tables (the default PSF) are built here

``is_precomputed()`` says whether anything is out of date.



What a render does
------------------

Before it starts, a render checks that the camera's tables are up to date.  If not, it builds them just as calling ``precompute()`` would, unless ``enable_auto_precompute(false)`` has been set, in which case it throws an error.  This is only meant to be used for hardware-in-the-loop runs, where every render (including the first) must not include the time taken to perform precomputation.

Setters validate their inputs immediately, so calling ``precompute()`` is not required to make sure the configuration is valid.

Renders on separate threads may share a camera.  If its tables are out date, the first to find it rebuilds them while the others wait.  That said, changing a camera mid-render is *not* safe, though there are essentially no good reasons to attempt this.
