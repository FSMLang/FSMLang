
#include "sub_priv.h"

ACTION_RETURN_TYPE UFMN(noAction)(FSM_TYPE_PTR pfsm)
{
    DBG_PRINTF("%s", __func__);
    (void) pfsm;

    return THIS(noEvent);
}

ACTION_RETURN_TYPE UFMN(send_subSub_e2)(FSM_TYPE_PTR pfsm)
{
    DBG_PRINTF("%s", __func__);
    (void) pfsm;

    return SUB_SUB_SUB(e2);
}

void UFMN(grab_parent_e1_data)(FSM_DATA_PTR pfsm_data, PARENT_DATA_TYPE_PTR pparent_data)
{
	DBG_PRINTF("%s", __func__);

	pfsm_data->sub_e1_count += pparent_data->e1_count;

	DBG_PRINTF("sub e1 accumulator: %u", pfsm_data->sub_e1_count);
}

