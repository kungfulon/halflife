#include "quakedef.h"
#include "d_iface.h"
#include "vid.h"
#include "sound.h"
#include "render.h"

edge_t *auxedges;
edge_t *r_edges;
edge_t *edge_p;
edge_t *edge_max;
surf_t *surfaces;
surf_t *surface_p;
surf_t *surf_max;
edge_t *newedges[1600];
edge_t *removeedges[1600];
espan_t *span_p;
espan_t *max_span_p;
int r_currentkey;
int current_iv;
int edge_head_u_shift20;
int edge_tail_u_shift20;
static void (*pdrawfunc)( void );
edge_t edge_head;
edge_t edge_tail;
edge_t edge_aftertail;
edge_t edge_sentinel;
float fv;

void R_GenerateSpans( void );
void R_GenerateSpansBackward( void );

void R_DrawCulledPolys( void )
{
	surf_t *s;
	msurface_t *pface;

	currententity = cl_entities;
	if ( r_worldpolysbacktofront )
	{
		for ( s = surface_p - 1; s > &surfaces[1]; s-- )
		{
			if ( !s->spans )
				continue;
			if ( s->flags & SURF_DRAWBACKGROUND )
				continue;
			pface = s->data;
			R_RenderPoly(pface, 15);
		}
	}
	else
	{
		for ( s = &surfaces[1]; s < surface_p; s++ )
		{
			if ( !s->spans )
				continue;
			if ( s->flags & SURF_DRAWBACKGROUND )
				continue;
			pface = s->data;
			R_RenderPoly(pface, 15);
		}
	}
}

void R_BeginEdgeFrame( void )
{
	int v;

	edge_p = r_edges;
	edge_max = &r_edges[r_numallocatededges];

	surface_p = &surfaces[2];
	surfaces[1].spans = NULL;
	surfaces[1].flags = SURF_DRAWBACKGROUND;

	if ( r_draworder.value )
	{
		pdrawfunc = R_GenerateSpansBackward;
		surfaces[1].key = 0;
		r_currentkey = 1;
	}
	else
	{
		pdrawfunc = R_GenerateSpans;
		surfaces[1].key = 0x7fffffff;
		r_currentkey = 0;
	}

	for ( v = r_refdef.vrect.y; v < r_refdef.vrectbottom; v++ )
	{
		removeedges[v] = NULL;
		newedges[v] = NULL;
	}
}

void R_InsertNewEdges( edge_t *edgestoadd, edge_t *edgelist )
{
	edge_t *next_edge;

	do
	{
		next_edge = edgestoadd->next;

		while ( edgelist->u < edgestoadd->u )
		{
			edgelist = edgelist->next;
			if ( edgelist->u >= edgestoadd->u )
				break;
			edgelist = edgelist->next;
			if ( edgelist->u >= edgestoadd->u )
				break;
			edgelist = edgelist->next;
			if ( edgelist->u >= edgestoadd->u )
				break;
			edgelist = edgelist->next;
		}

		edgestoadd->next = edgelist;
		edgestoadd->prev = edgelist->prev;
		edgelist->prev->next = edgestoadd;
		edgelist->prev = edgestoadd;
	} while ( (edgestoadd = next_edge) != NULL );
}

void R_RemoveEdges( edge_t *pedge )
{
	do
	{
		pedge->next->prev = pedge->prev;
		pedge->prev->next = pedge->next;
		pedge = pedge->nextremove;
	} while ( pedge );
}

void R_StepActiveU( edge_t *pedge )
{
	edge_t *pnext_edge, *pwedge;

	for ( ;; )
	{
		pedge->u += pedge->u_step;
		if ( pedge->u < pedge->prev->u )
			goto pushback;
		pedge = pedge->next;

		pedge->u += pedge->u_step;
		if ( pedge->u < pedge->prev->u )
			goto pushback;
		pedge = pedge->next;

		pedge->u += pedge->u_step;
		if ( pedge->u < pedge->prev->u )
			goto pushback;
		pedge = pedge->next;

		pedge->u += pedge->u_step;
		if ( pedge->u < pedge->prev->u )
			goto pushback;
		pedge = pedge->next;
		continue;

pushback:
		if ( pedge == &edge_aftertail )
			return;

		pnext_edge = pedge->next;
		pedge->next->prev = pedge->prev;
		pedge->prev->next = pedge->next;

		pwedge = pedge->prev->prev;
		while ( pwedge->u > pedge->u )
			pwedge = pwedge->prev;

		pedge->next = pwedge->next;
		pedge->prev = pwedge;
		pedge->next->prev = pedge;
		pwedge->next = pedge;

		pedge = pnext_edge;
		if ( pedge == &edge_tail )
			return;
	}
}

void R_CleanupSpan( void )
{
	surf_t *surf;
	int iu;
	espan_t *span;

	surf = surfaces[1].next;
	iu = edge_tail_u_shift20;
	if ( iu > surf->last_u )
	{
		span = span_p++;
		span->u = surf->last_u;
		span->count = iu - span->u;
		span->v = current_iv;
		span->pnext = surf->spans;
		surf->spans = span;
	}

	do
	{
		surf->spanstate = 0;
		surf = surf->next;
	} while ( surf != &surfaces[1] );
}

void R_LeadingEdgeBackwards( edge_t *edge )
{
	espan_t *span;
	surf_t *surf, *surf2;
	int iu;

	surf = &surfaces[edge->surfs[1]];
	if ( ++surf->spanstate != 1 )
		return;

	surf2 = surfaces[1].next;
	if ( surf->key > surf2->key )
		goto newtop;
	if ( surf->insubmodel && surf->key == surf2->key )
		goto newtop;

	do
	{
		do
		{
			surf2 = surf2->next;
		} while ( surf->key < surf2->key );
	} while ( surf->key == surf2->key && !surf->insubmodel );
	goto insert;

newtop:
	iu = edge->u >> 20;
	if ( iu > surf2->last_u )
	{
		span = span_p++;
		span->u = surf2->last_u;
		span->count = iu - span->u;
		span->v = current_iv;
		span->pnext = surf2->spans;
		surf2->spans = span;
	}
	surf->last_u = iu;

insert:
	surf->next = surf2;
	surf->prev = surf2->prev;
	surf2->prev->next = surf;
	surf2->prev = surf;
}

void R_TrailingEdge( surf_t *surf, edge_t *edge )
{
	espan_t *span;
	int iu;

	if ( --surf->spanstate != 0 )
		return;
	if ( surf->insubmodel )
		r_bmodelactive--;

	if ( surf == surfaces[1].next )
	{
		iu = edge->u >> 20;
		if ( iu > surf->last_u )
		{
			span = span_p++;
			span->u = surf->last_u;
			span->count = iu - span->u;
			span->v = current_iv;
			span->pnext = surf->spans;
			surf->spans = span;
		}
		surf->next->last_u = iu;
	}

	surf->prev->next = surf->next;
	surf->next->prev = surf->prev;
}

void R_LeadingEdge( edge_t *edge )
{
	espan_t *span;
	surf_t *surf, *surf2;
	int iu;
	double fu, newzi, testzi, newzibottom, newzitop;

	if ( !edge->surfs[1] )
		return;
	surf = &surfaces[edge->surfs[1]];
	if ( ++surf->spanstate != 1 )
		return;

	if ( surf->insubmodel )
		r_bmodelactive++;
	surf2 = surfaces[1].next;

	if ( surf->key < surf2->key )
		goto newtop;

	if ( surf->insubmodel && surf->key == surf2->key )
	{
		fu = (edge->u - 0xfffff) * (1.0 / 0x100000);
		newzi = surf->d_ziorigin + fv * surf->d_zistepv + fu * surf->d_zistepu;
		newzibottom = newzi * 0.99;
		newzitop = newzi * 1.01;
		testzi = surf2->d_ziorigin + fv * surf2->d_zistepv + fu * surf2->d_zistepu;

		if ( newzibottom >= testzi )
			goto newtop;
		if ( newzitop >= testzi && surf->d_zistepu >= surf2->d_zistepu )
			goto newtop;
	}

	for ( ;; )
	{
		do
		{
			surf2 = surf2->next;
		} while ( surf2->key < surf->key );

		if ( surf->key != surf2->key )
			break;

		if ( !surf->insubmodel )
			continue;

		fu = (edge->u - 0xfffff) * (1.0 / 0x100000);
		newzi = surf->d_ziorigin + fv * surf->d_zistepv + fu * surf->d_zistepu;
		testzi = surf2->d_ziorigin + fv * surf2->d_zistepv + fu * surf2->d_zistepu;

		newzibottom = newzi * 0.99;
		if ( newzibottom >= testzi )
			break;
		newzitop = newzi * 1.01;
		if ( newzitop >= testzi && surf->d_zistepu >= surf2->d_zistepu )
			break;
	}
	goto insert;

newtop:
	iu = edge->u >> 20;
	if ( iu > surf2->last_u )
	{
		span = span_p++;
		span->u = surf2->last_u;
		span->count = iu - span->u;
		span->v = current_iv;
		span->pnext = surf2->spans;
		surf2->spans = span;
	}
	surf->last_u = iu;

insert:
	surf->next = surf2;
	surf->prev = surf2->prev;
	surf2->prev->next = surf;
	surf2->prev = surf;
}

void R_GenerateSpans( void )
{
	edge_t *edge;
	surf_t *surf;

	r_bmodelactive = 0;
	surfaces[1].next = surfaces[1].prev = &surfaces[1];
	surfaces[1].last_u = edge_head_u_shift20;

	for ( edge = edge_head.next; edge != &edge_tail; edge = edge->next )
	{
		if ( edge->surfs[0] )
		{
			surf = &surfaces[edge->surfs[0]];
			R_TrailingEdge(surf, edge);
			if ( !edge->surfs[1] )
				continue;
		}

		R_LeadingEdge(edge);
	}
	R_CleanupSpan();
}

void R_GenerateSpansBackward( void )
{
	edge_t *edge;

	r_bmodelactive = 0;
	surfaces[1].next = surfaces[1].prev = &surfaces[1];
	surfaces[1].last_u = edge_head_u_shift20;

	for ( edge = edge_head.next; edge != &edge_tail; edge = edge->next )
	{
		if ( edge->surfs[0] )
			R_TrailingEdge(&surfaces[edge->surfs[0]], edge);

		if ( edge->surfs[1] )
			R_LeadingEdgeBackwards(edge);
	}
	R_CleanupSpan();
}

void R_ScanEdges( void )
{
	int iv, bottom;
	byte basespans[6000 * sizeof(espan_t) + 32];
	espan_t *basespan_p;
	surf_t *s;

	basespan_p = (espan_t *)(((int)basespans + 31) & ~31);
	max_span_p = &basespan_p[6000 - r_refdef.vrect.width];
	span_p = basespan_p;

	edge_head.u = r_refdef.vrect.x << 20;
	edge_head_u_shift20 = edge_head.u >> 20;
	edge_head.u_step = 0;
	edge_head.prev = NULL;
	edge_head.next = &edge_tail;
	edge_head.surfs[0] = 0;
	edge_head.surfs[1] = 1;

	edge_tail.u = (r_refdef.vrectright << 20) + 0xfffff;
	edge_tail_u_shift20 = edge_tail.u >> 20;
	edge_tail.u_step = 0;
	edge_tail.prev = &edge_head;
	edge_tail.next = &edge_aftertail;
	edge_tail.surfs[0] = 1;
	edge_tail.surfs[1] = 0;

	edge_aftertail.u = -1;
	edge_aftertail.u_step = 0;
	edge_aftertail.next = &edge_sentinel;
	edge_aftertail.prev = &edge_tail;

	edge_sentinel.u = 0xd0000000;
	edge_sentinel.prev = &edge_aftertail;

	bottom = r_refdef.vrectbottom - 1;
	for ( iv = r_refdef.vrect.y; iv < bottom; iv++ )
	{
		current_iv = iv;
		fv = (float)iv;
		surfaces[1].spanstate = 1;

		if ( newedges[iv] )
			R_InsertNewEdges(newedges[iv], edge_head.next);

		pdrawfunc();

		if ( span_p >= max_span_p )
		{
			S_ExtraUpdate();

			if ( r_drawculledpolys )
				R_DrawCulledPolys();
			else
				D_DrawSurfaces();

			for ( s = &surfaces[1]; s < surface_p; s++ )
				s->spans = NULL;
			span_p = basespan_p;
		}

		if ( removeedges[iv] )
			R_RemoveEdges(removeedges[iv]);

		if ( edge_head.next != &edge_tail )
			R_StepActiveU(edge_head.next);
	}

	current_iv = iv;
	fv = (float)iv;
	surfaces[1].spanstate = 1;

	if ( newedges[iv] )
		R_InsertNewEdges(newedges[iv], edge_head.next);

	pdrawfunc();

	if ( r_drawculledpolys )
		R_DrawCulledPolys();
	else
		D_DrawSurfaces();
}
