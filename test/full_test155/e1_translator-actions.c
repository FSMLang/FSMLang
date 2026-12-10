#include "e1_translator_priv.h"


void UFMN(grab_data)(FSM_DATA_PTR pfsm_data, PARENT_DATA_TYPE_PTR pparent_data, pTEST_FSM_EVENT_DATA pevent_data)
{
    DBG_PRINTF("%s", __func__);
    (void) pevent_data;

    pfsm_data->pparent_data = pparent_data;
}

void UFMN(a0)(FSM_TYPE_PTR pfsm)
{
    DBG_PRINTF("%s", __func__);
    (void) pfsm;
}

void UFMN(a1)(FSM_TYPE_PTR pfsm)
{
    DBG_PRINTF("%s", __func__);

    pfsm->data.pparent_data->i += pfsm->data.pparent_data->pe1_data->i;
}

void UFMN(a2)(FSM_TYPE_PTR pfsm)
{
    DBG_PRINTF("%s", __func__);

    pfsm->data.pparent_data->j += pfsm->data.pparent_data->pe1_data->i;
}

void UFMN(a3)(FSM_TYPE_PTR pfsm)
{
    DBG_PRINTF("%s", __func__);

    pfsm->data.pparent_data->k += pfsm->data.pparent_data->pe1_data->i;
}

void UFMN(a4)(FSM_TYPE_PTR pfsm)
{
    DBG_PRINTF("%s", __func__);

    pfsm->data.pparent_data->l += pfsm->data.pparent_data->pe1_data->i;
}

