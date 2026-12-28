/*
	fsm_priv.h

	Contains definitions, &c. private to the fsmlang compiler


		FSMLang (fsm) - A Finite State Machine description language.
    Copyright (C) 2002  Steven Stanton

    This program is free software; you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation; either version 2 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program; if not, write to the Free Software
    Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA

		Steven Stanton
		ringwinner@users.sourceforge.net

		For the latest on FSMLang: http://fsmlang.sourceforge.net

		And, finally, your possession of this source code implies nothing.

*/

#ifndef _FSM_PRIV_H
#define _FSM_PRIV_H

#include <stdio.h>
#include <stdbool.h>

#include "list.h"

#ifdef FSMLANG_DEVELOP
#define FSMLANG_DEVELOP_PRINTF(A, ...) if (A) fprintf(A, __VA_ARGS__)
#define FDPC(A, B)\
(fprintf(A, "/* [%s] is %s */\n", #B, (B) ? "true" : "false"), (B))
#define FDPC_NR(A, B)\
fprintf(A, "/* [%s] is %s */\n", #B, (B) ? "true" : "false")
#else
#define FSMLANG_DEVELOP_PRINTF(...)
#define FDPC(A, B) (B)
#define FDPC_NR(A, B) (B)
#endif

#define RETURN_IF_NULL(A) \
if (!(A))                 \
{                         \
	return;               \
}                         \

#define NO_EVENT      -1   //this is used as the "order" of noEvent.
#define NO_TRANSITION -1   //this is used as the "order" of noTransition.
#define createFileName(A, B) joinStrings((A), (B))


/**
	These flags track the modifiers
		of "machine" and also the action return specifiers.
*/
typedef enum {
  mfNone
	, mfReentrant                 = 1
	, mfActionsReturnStates       = 2
   , mfActionsReturnVoid         = 4
   , mfActionsReturnDeclared     = 8
   , mfTranslatorsReturnEvents   = 16
   , mfTranslatorsReturnDeclared = 32
   , mfStateImplementing         = 64
   , mfTranslatorImplementing    = 128
} MOD_FLAGS;

typedef enum {
   sfNone
   , sfInibitSubMachines           = 1
   , sfHasEntryFn                  = 2
   , sfHasExitFn                   = 4
   , sfImplementedBySubMachine     = 8
} STATE_FLAGS;

typedef enum {
    mpidf_none
    , mpidf_implements_state       = 1
    , mpidf_implements_translator  = 2
} MACHINE_PID_FLAGS;

typedef enum {
    tf_none
    , tf_consuming                              = 1
    , tf_implemented_by_sub_machine             = 2
    , tf_exclusively_implemented_by_sub_machine = 4
} TRANSLATOR_FLAGS;
#define TF_BY_MACHINE (tf_implemented_by_sub_machine | tf_exclusively_implemented_by_sub_machine)

typedef enum HORIZONTAL_PLACEMENT {
   hp_none_given
   , hp_left
   , hp_center
   , hp_right
} HORIZONTAL_PLACEMENT;

typedef enum VERTICAL_PLACEMENT {
   vp_none_given
   , vp_top
   , vp_center
   , vp_bottom
} VERTICAL_PLACEMENT;

/**
 * Set the letter case for outputting
 * ancestry.
 * 
 * @author sstan (10/20/2023)
 */
typedef enum ANCESTRY_LETTER_CASE {
	alc_upper
	, alc_lower
} ANCESTRY_LETTER_CASE;

typedef enum ANCESTRY_INCLUSION
{
	ai_omit_self        = 1
	, ai_include_self   = 2
	, ai_omit_ultimate  = 4
	, ai_stop_at_parent = 8
} ANCESTRY_INCLUSION;

#define ACTIONS_RETURN_FLAGS (mfActionsReturnStates | mfActionsReturnVoid)
#define ARTIFACTS_IMPLEMENTING_FLAGS (mfStateImplementing | mfTranslatorImplementing)
#define TRANSLATORS_RETURN_EVENTS(A) (((A)->data_translator_count > 0) && (((A)->modFlags & mfTranslatorsReturnEvents) \
|| ((A)->modFlags & ARTIFACTS_IMPLEMENTING_FLAGS)))
#define TRANSLATORS_FORCED_TO_RETURN_EVENTS(A) (((A)->modFlags & ARTIFACTS_IMPLEMENTING_FLAGS) \
&& !((A)->modFlags & mfTranslatorsReturnEvents))
#define TRANSLATORS_DESIGNED_TO_RETURN_EVENTS(A) ((A)->modFlags & mfTranslatorsReturnEvents)

typedef struct _id_info_				 ID_INFO,                 *pID_INFO;
typedef struct _action_se_info_	         ACTION_SE_INFO,          *pACTION_SE_INFO;
typedef struct _matrix_info_	         MATRIX_INFO,             *pMATRIX_INFO;
typedef struct _action_info_		     ACTION_INFO,             *pACTION_INFO;
typedef struct _machine_info_		     MACHINE_INFO,            *pMACHINE_INFO;
typedef struct _state_and_event_decls_   STATE_AND_EVENT_DECLS,   *pSTATE_AND_EVENT_DECLS;
typedef struct _statement_decl_list_     STATEMENT_DECL_LIST,     *pSTATEMENT_DECL_LIST;   
typedef struct _actions_and_transitions_ ACTIONS_AND_TRANSITIONS, *pACTIONS_AND_TRANSITIONS;
typedef struct _action_decl_             ACTION_DECL,             *pACTION_DECL;
typedef struct _machine_qualifier_       MACHINE_QUALIFIER,       *pMACHINE_QUALIFIER;
typedef struct _machine_prefix_          MACHINE_PREFIX,          *pMACHINE_PREFIX;
typedef struct _iterator_helper_         ITERATOR_HELPER,         *pITERATOR_HELPER;

typedef struct _event_data_              EVENT_DATA,              *pEVENT_DATA;
typedef struct _state_data_              STATE_DATA,              *pSTATE_DATA;
/* The following must not be confused with ACTION_INFO */
typedef struct _action_data_             ACTION_DATA,             *pACTION_DATA;
typedef struct _translator_data_         TRANSLATOR_DATA,             *pTRANSLATOR_DATA;
typedef struct _data_field_              DATA_FIELD,              *pDATA_FIELD;
typedef union  _data_type_union_         DATA_TYPE_UNION,         *pDATA_TYPE_UNION;
typedef struct _data_type_struct_        DATA_TYPE_STRUCT,        *pDATA_TYPE_STRUCT;
typedef struct _data_field_name_         DATA_FIELD_NAME,         *pDATA_FIELD_NAME;
typedef struct _user_event_data_         USER_EVENT_DATA,         *pUSER_EVENT_DATA;
typedef struct _native_info_             NATIVE_INFO,             *pNATIVE_INFO;
typedef struct _event_sequence_node_     EVENT_SEQUENCE_NODE,     *pEVENT_SEQUENCE_NODE;
typedef struct _event_sequence_          EVENT_SEQUENCE,          *pEVENT_SEQUENCE;
typedef struct _return_choice_data_      RETURN_CHOICE_DATA,      *pRETURN_CHOICE_DATA;
typedef struct _machine_pid_data_        MACHINE_PID_DATA,        *pMACHINE_PID_DATA;
typedef struct _transition_fn_data_      TRANSITION_FN_DATA,      *pTRANSITION_FN_DATA;

typedef union  _pid_type_data_           PID_TYPE_DATA,           *pPID_TYPE_DATA;

struct _event_sequence_node_
{
	pID_INFO pevent;
	pID_INFO pnew_state;
};

struct _event_sequence_
{
   pID_INFO name;
   char     *docCmt;
   pID_INFO initial_state;
   pID_INFO final_state;
   pLIST    sequence;
};

struct _user_event_data_
{
   pLIST    data_fields;
   pID_INFO translator;
};

struct _state_data_
{
   STATE_FLAGS state_flags;
   pID_INFO    entry_fn;
   pID_INFO    exit_fn;
   unsigned    event_density_pct;
   pLIST       pevents_handled;
   pLIST       pinbound_transitions;
   pLIST       poutbound_transitions;
   pLIST       pactions_list;
   pID_INFO    implementingMachine;
};

struct _event_data_
{
   pID_INFO         externalDesignation;
   pLIST            psharing_sub_machines;
   bool             shared_with_parent;
   pID_INFO         parent_event;
   unsigned         state_implementing_sharer_count;
   unsigned         translator_implementing_sharer_count;
   unsigned         single_pai_state_count;
   pACTION_INFO     psingle_pai;
   bool             single_pai_for_all_states;
   pUSER_EVENT_DATA puser_event_data;
   pLIST            phandling_states;
   pLIST            pactions_list;
   unsigned         state_density_pct;
   bool             consumed_by_translator;
};

struct _action_data_
{
	pACTION_INFO    actionInfo;
	pLIST           action_returns_decl;
};

struct _translator_data_
{
   TRANSLATOR_FLAGS flags;
	pLIST            returns_decl;
   bool             consuming;
   pID_INFO         implementingMachine;
   pID_INFO         pevent;
};

struct _machine_pid_data_
{
    MACHINE_PID_FLAGS mpid_flags;
    pLIST             implementedArtifacts;
    pMACHINE_INFO     pmi;
    pLIST             returns_decl;
};

/**
 * One choice in a 'guardFn returns ...' declaration.
 * Mode A: condition_fn == NULL, is_otherwise == false (plain state name).
 * Mode B: either condition_fn != NULL ('when <condFn>') or is_otherwise == true ('otherwise').
 */
struct _return_choice_data_
{
	pID_INFO state;         /* the return state (or noTransition) */
	pID_INFO condition_fn;  /* when <condFn>; NULL for Mode A or 'otherwise' */
	bool     is_otherwise;  /* true only for the 'otherwise' choice */
};

struct _transition_fn_data_      
{
    pLIST           returns_decl;
    pLIST           returns_cond_decl; /* Mode B: list of pRETURN_CHOICE_DATA; NULL means Mode A */
};

union _pid_type_data_
{
    EVENT_DATA         event_data;
    STATE_DATA         state_data;
    ACTION_DATA        action_data;
    TRANSLATOR_DATA    translator_data;
    MACHINE_PID_DATA   machine_pid_data;
    TRANSITION_FN_DATA transition_fn_data;
};

typedef enum
{
   dtt_simple
   , dtt_union 
   , dtt_struct 
} DATA_TYPE_TYPE;

union _data_type_union_
{
   pID_INFO         name;
   pLIST            members;
};

struct _data_type_struct_
{
   DATA_TYPE_TYPE    dtt;
   DATA_TYPE_UNION   dtu;
   unsigned          indirection_level;
   bool              is_array;
   char            * dimension;
};

struct _data_field_              
{
   pID_INFO            data_field_name;
   pDATA_TYPE_STRUCT   pdts;
};

struct _iterator_helper_
{
   FILE             *fout;
   pMACHINE_INFO    pmi;
   pID_INFO         pid;
   pACTION_INFO     pai;
   bool             error;
   bool             first;
   int              event;
   int              state;
   unsigned         *counter0;
   unsigned         *counter1;
   unsigned         tab_level;
   bool             found;
   LIST_ITERATOR_FN pfn_sub_iterator;
   char             *str;                  //!< for general use
	pLIST_ELEMENT   pOtherElem;            //!< for general use
};


struct _machine_prefix_ 
{
   pMACHINE_INFO pmachineInfo;
};

struct _action_decl_            
{
   pLIST action_list;
   pLIST action_info_list;
   pLIST transition_list;
   pLIST transition_fn_list;
};

struct _actions_and_transitions_
{
   pLIST action_list;
   pLIST action_info_list;
   pLIST transition_list;
   pLIST transition_fn_list;
   pLIST machine_list;
};

struct _statement_decl_list_
{
   pLIST                    data;
   pSTATE_AND_EVENT_DECLS   pstate_and_event_decls;
   pACTIONS_AND_TRANSITIONS pactions_and_transitions;
   pLIST                    sequences;
};

struct _state_and_event_decls_
{
   pLIST state_decls;
   pLIST event_decls;
};

struct _id_info_ {
  char           *name;
  int             type;
  int             order;
  char           *docCmnt;
  PID_TYPE_DATA   type_data;
  pMACHINE_INFO   powningMachine;
  pID_INFO        pfield_type;
  pDATA_FIELD     pdata_field;
};

struct _action_se_info_ {
  pID_INFO  			se;
  pACTION_SE_INFO next;
};

struct _matrix_info_ {
  pLIST	state_list;
  pLIST	event_list;
};

struct _action_info_
{
	pID_INFO         action;
	pMATRIX_INFO     matrix;
	pID_INFO         transition;
	pACTION_INFO     nextAction;
	char             *docCmnt;
};


struct _native_info_ {
   char *prologue;
   char *epilogue;
};
struct _machine_qualifier_
{
   MOD_FLAGS			modFlags;
   pID_INFO      machineTransition;
   char          *native_impl_prologue;
   char          *native_impl_epilogue;
};

struct _machine_info_ {
  pMACHINE_INFO parent;
  pLIST         state_list;
  unsigned      external_state_designation_count;
  unsigned      parent_event_reference_count;
  unsigned      data_translator_count;
  unsigned      translators_implemented_by_machine;
  unsigned      translators_implemented_exclusively_by_machine;
  unsigned      data_block_count;
  unsigned      submachine_inhibitor_count;
  unsigned      submachines_wanting_parent_data_count;
  pLIST         event_list;
  unsigned      external_event_designation_count;
  pLIST         transition_list;
  pLIST         transition_fn_list;
  pLIST         action_list;
  pID_INFO      name;
  pLIST         action_info_list;
  pACTION_INFO  **actionArray;
  pLIST          data;
  char          *native_prologue;
  char          *native_epilogue;
  char          *native_impl_prologue;
  char          *native_impl_epilogue;
  MOD_FLAGS      modFlags;
  pID_INFO      machineTransition;
  pLIST         machine_list;
  unsigned      shared_event_count;
  pLIST         id_list;
  bool          has_single_pai_events;
  bool          executes_fns_on_state_transitions;
  unsigned      states_with_entry_fns_count;
  unsigned      states_with_exit_fns_count;
  unsigned      sub_machine_depth;
  unsigned      events_with_zero_handlers;
  unsigned      events_with_one_handler;
  unsigned      states_with_zero_events;
  unsigned      states_with_one_event;
  unsigned      states_with_no_way_in;
  unsigned      states_with_no_way_out;
  unsigned      states_implemented_by_machine;
  unsigned      average_state_event_density_pct;
  unsigned      average_event_state_density_pct;
  pLIST         sequences;
  pLIST         implemented_artifacts;
  bool          heterogeneous_children;
};

/* lexer id list handlers */
extern pLIST id_list;
int  add_id(pLIST, int, char *, pID_INFO *);
bool add_unique_id(pLIST, int, char *, pID_INFO *);
int  lookup_id(pLIST, char *, pID_INFO *);
void free_ids(pLIST);

/** _A is pID_INFO; _B is new type (int)   */
#define set_id_type(_A,_B) (_A)->type = _B

/* parser info */
void freeMachineInfo(pMACHINE_INFO);

/* other general utilities */
FILE *openFile(char *, char *);
char *joinStrings(char *,char *);
char *eventNameByIndex(pMACHINE_INFO,int);
pID_INFO eventPidByIndex(pMACHINE_INFO,int);
char *stateNameByIndex(pMACHINE_INFO,int);
pID_INFO statePidByIndex(pMACHINE_INFO,int);
pID_INFO transitionPidByIndex(pMACHINE_INFO,int);
int  allocateActionArray(pMACHINE_INFO);
int  allocateActionArray2(pACTION_INFO***,unsigned,unsigned);
char *getFileNameNoDir(const char *);
void enumerate_pid_list(pLIST);
void count_external_declarations(pLIST,unsigned*);
void count_sub_machine_inhibitors(pLIST,unsigned*);
void count_parent_event_referenced(pLIST,unsigned*);
void count_shared_events(pLIST,unsigned*);
void count_event_user_data_attributes(pLIST,unsigned*,unsigned*);
void count_states_with_entry_exit_fns(pLIST,unsigned*,unsigned*);
void count_states_with_zero_events(pLIST,unsigned*);
void count_states_with_one_event(pLIST,unsigned*);
void count_states_with_no_way_in(pLIST,unsigned*);
void count_states_with_no_way_out(pLIST,unsigned*);
void count_states_implemented_by_machine(pLIST,unsigned*);
void count_translators_implemented_by_machine(pLIST,unsigned*,unsigned*);
void count_events_with_zero_handlers(pLIST,unsigned*);
void count_events_with_one_handler(pLIST,unsigned*);
void compute_event_and_state_density_pct(pMACHINE_INFO);
bool populate_action_array(pMACHINE_INFO,FILE*);
int  copyFileContents(const FILE*,const char*);
bool printAncestry(pMACHINE_INFO,FILE*,char*,ANCESTRY_LETTER_CASE,ANCESTRY_INCLUSION);
void printNameWithAncestry(char*,pMACHINE_INFO,FILE*,char*,ANCESTRY_LETTER_CASE,ANCESTRY_INCLUSION);
char *nameWithAncestry(char*,pMACHINE_INFO,char**,char*,ANCESTRY_LETTER_CASE,ANCESTRY_INCLUSION);
pMACHINE_INFO ultimateAncestor(pMACHINE_INFO);
unsigned maxDepth(pMACHINE_INFO);
void print_tab_levels(FILE*,unsigned);
void streamStrCaseAware(FILE*,char*,ANCESTRY_LETTER_CASE);
void increase_sub_machine_depth(pMACHINE_INFO);
int newfile(char*);
int popfile(void);
void set_compacting(pMACHINE_INFO,unsigned);
void print_doc_cmnt_as_doxygen_block(FILE*,char*,bool); 
void eat_initial_white_space(FILE*,char*,char*);

#ifdef PARSER_DEBUG
void parser_debug_print_state_list(pLIST,FILE*);
void parser_debug_print_event_list(pLIST,FILE*);
void parser_debug_print_id_list_names(pLIST,pMACHINE_INFO,FILE*,char*);
void parser_debug_print_action_list_deep(pLIST,pMACHINE_INFO,FILE*);
void parser_debug_print_transition_list(pLIST,FILE*);
void parser_debug_print_transition_fn_list(pLIST,FILE*);
void parser_debug_print_data_block(pLIST,FILE*);
void parser_debug_print_event_sequences(pMACHINE_INFO,FILE*);
#endif

/* general use data */
extern char                 *me;	/* main will set this to the program name (argv[0]) */
extern char                 *inputFileName;
extern char                 *inputFilePath;
extern bool                 generate_instance;
extern unsigned             num_instances;
extern bool                 compact_action_array;
extern bool                 generate_weak_fns;
extern bool                 force_generation_of_event_passing_actions;
extern bool                 core_logging_only;
extern bool                 include_svg_img;
extern bool                 short_dbg_names;
extern bool                 add_machine_name;
extern bool                 generate_run_function;
extern bool                 add_event_cross_reference;
extern bool                 add_plantuml_title;
extern bool                 add_plantuml_legend;
extern bool                 exclude_events_from_plantuml_legend;
extern bool                 exclude_states_from_plantuml_legend;
extern bool                 exclude_actions_from_plantuml_legend;
extern HORIZONTAL_PLACEMENT plantuml_legend_horizontal_placement;
extern VERTICAL_PLACEMENT   plantuml_legend_vertical_placement;
extern pLIST                pplantuml_prefix_strings_list;
extern pLIST                pplantuml_prefix_files_list;
extern bool                 output_generated_file_names_only;
extern bool                 output_header_files;
extern bool                 output_make_recipe;
extern bool                 short_user_fn_names;
extern bool                 print_action_array;
extern bool                 convenience_macros_in_public_header;
extern bool                 add_profiling_macros;
extern bool                 profile_sub_fsms;
extern char                 *empty_cell_fn;
extern bool                 inhibiting_states_share_events;
extern bool                 include_uml_objects;
extern bool                 weak_fn_separate_file;
extern bool                 add_doxygen_blocks;
extern int                  find_on_sub_machine_depth;
extern bool                 find_on_top_level_machine_data;
extern bool                 find_on_event_data;
extern bool                 use_sphinx_scrollable_ext;
extern bool                 find_on_machine_implemented_translators;
extern bool                 find_on_exclusively_machine_implemented_translators;

#define LOOKUP	0	/* default - not defined in the parser */

/* other useful macros */
#define CHECK_AND_FREE(A)	if ( A ) { free( A ); A = NULL; }
#define FREE_AND_CLEAR(A) free( A ); A = NULL;
#define FCLOSE_AND_CLEAR(A) if (A) { fclose( A ); A = NULL; }

/*
	Output generation.

	Once the machine is parsed, we need to generate some output.

	The output object will have three functions:
		1) initOutput - called to initialize the outputer
		2) writeMachine - called each time a machine is successfully parsed
		3) closeOutput - called to close the outputer.

	Only one instance of an output device will be run at a time.
*/

typedef struct _fsm_output_generator_         FSMOutputGenerator
                                              , *pFSMOutputGenerator;
typedef struct _fsm_output_generator_factory_ FSMOutputGeneratorFactoryStr
                                                , *pFSMOutputGeneratorFactoryStr;

typedef int (*fpInitOutput)(pFSMOutputGenerator,char *);
typedef void (*fpWriteMachine)(pFSMOutputGenerator,pMACHINE_INFO);
typedef void (*fpCloseOutput)(pFSMOutputGenerator,int);

typedef pFSMOutputGenerator (*fpFSMOutputGeneratorFactory)(pFSMOutputGenerator);

struct _fsm_output_generator_
{
	fpInitOutput	            initOutput;
	fpWriteMachine	            writeMachine;
	fpCloseOutput	            closeOutput;
	fpFSMOutputGeneratorFactory fsmogFactory;
};

struct _fsm_output_generator_factory_
{
	fpFSMOutputGeneratorFactory fsmogf;
	pFSMOutputGenerator         parent_fsmog;
};

extern void yyerror(char*);

void write_machines(pLIST,fpFSMOutputGeneratorFactory, pFSMOutputGenerator);
bool print_machine_component(pLIST_ELEMENT,void*);
bool print_sub_machine_event(pLIST_ELEMENT,void*);
bool print_sub_machine_component_name(pLIST_ELEMENT,void*);
bool print_sub_machine_events(pLIST_ELEMENT,void*);
bool print_sub_machine_event_names(pLIST_ELEMENT,void*);
bool print_data_field(pLIST_ELEMENT,void*);
bool print_event_sequence(pLIST_ELEMENT,void*);
bool print_event_sequence_event(pLIST_ELEMENT,void*);
bool match_transition(pLIST_ELEMENT,void*);
bool find_machine_implemented_states(pLIST_ELEMENT,void*);
char *create_string_from_file(FILE*,unsigned long*);
pID_INFO get_transition(pMACHINE_INFO,unsigned,unsigned);
pID_INFO get_action(pMACHINE_INFO,unsigned,unsigned);
char *create_sequence_name(unsigned);
bool find_legitimate_sharer(pLIST_ELEMENT,void*);


#endif /* ----------- nothing below this line ---------------- */
