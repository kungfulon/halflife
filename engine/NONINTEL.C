// No runtime patching is needed by the C surface drawers.
void R_Surf8Patch()
{
}

void R_Surf16Patch()
{
}

void R_SurfacePatch( void )
{
	R_Surf16Patch();
}
