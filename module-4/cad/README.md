# CAD files

The final weather panel was generated with CadQuery, not manually sketched in Onshape. `build.py` is the editable parametric source; STEP files are editable exchange geometry and STLs are print meshes. The separate earlier Onshape Lab 4 horn exercise is not the final adapter used here.

Print one panel, one arrow adapter, and two feet. The combined plate STL already contains that quantity. `fit_check.py` generates the optional fit coupon and tab. Run scripts from this directory with Python, CadQuery, trimesh, and NumPy installed; `build.py` writes exports beside itself. Text generation can depend on local font availability. Existing exports are supplied so printing does not require regenerating them.

`validation.json` records geometric mesh checks, not fit guarantees. The final assembly used the stock SG90 horn under the printed adapter. The parts preview in the blog is a render of these files, not an Onshape screenshot.
