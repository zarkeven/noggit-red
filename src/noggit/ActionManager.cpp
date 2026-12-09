// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#include "ActionManager.hpp"
#include <noggit/MapView.h>

using namespace Noggit;

std::deque<Action*>* ActionManager::getActionStack()
{
  return &_action_stack;
}

Action* ActionManager::getCurrentAction() const
{
  return _cur_action;
}

void ActionManager::setCurrentAction(unsigned index)
{
  if (_cur_action || _action_stack.empty())
    return;

  int const index_diff = static_cast<int>(index) - static_cast<int>(_undo_index);

  if (!index_diff)
    return;

  if (index_diff > 0)
  {
    for (int i = 0; i < index_diff; ++i)
      undo();
  }
  else
  {
    for (int i = 0; i < -index_diff; ++i)
      redo();
  }
}


void ActionManager::setLimit(unsigned limit)
{
  _limit = limit;
}

unsigned ActionManager::limit() const
{
  return _limit;
}

void ActionManager::purge()
{
  _cur_action = nullptr;
  for (auto& action : _action_stack)
  {
    delete action;
  }
  _action_stack.clear();
  _undo_index = 0;
  emit purged();
}

Action* ActionManager::beginAction(MapView* map_view
                                   , int flags
                                   , int modality_controls)
{
  if (_cur_action)
    return _cur_action;

  if (!(flags & eDO_NOT_WRITE_HISTORY))
  {
    // clean canceled actions (do not pop more than we have)
    if (_undo_index)
    {
      unsigned const n = _undo_index < _action_stack.size()
                       ? _undo_index
                       : static_cast<unsigned>(_action_stack.size());
      for (unsigned i = 0; i < n; ++i)
      {
        if (_action_stack.empty())
          break;
        delete _action_stack.back();
        _action_stack.pop_back();
        emit popBack();
      }
      _undo_index = 0;
    }

    // prevent undo stack overflow
    if (_action_stack.size() == _limit)
    {
      Action* old_action = _action_stack.front();
      delete old_action;
      _action_stack.pop_front();
      emit popFront();
    }
  }

  auto action = new Action(map_view);
  _action_stack.push_back(action);

  action->setFlags(flags);
  action->setModalityControllers(modality_controls);

  _cur_action = action;

  emit onActionBegin(action);

  return action;
}

void ActionManager::endAction()
{
  if (!_cur_action)
    return;

  _cur_action->finish();
  if (!(_cur_action->getFlags() & eDO_NOT_WRITE_HISTORY))
  {
    emit addedAction(_cur_action);
  }
  else if (!_action_stack.empty())
  {
    _action_stack.pop_back();
  }

  emit onActionEnd(_cur_action);
  _cur_action = nullptr;
  emit currentActionChanged(_undo_index);
}

void ActionManager::endActionOnModalityMismatch(unsigned modality_controls)
{
  if (!_cur_action)
    return;

  if (!_cur_action->getModalityControllers())
    return;

  if ((modality_controls & _cur_action->getModalityControllers()) != _cur_action->getModalityControllers())
  {
    _cur_action->finish();
    if (!(_cur_action->getFlags() & eDO_NOT_WRITE_HISTORY))
    {
      emit addedAction(_cur_action);
    }
    else if (!_action_stack.empty())
    {
      _action_stack.pop_back();
    }
    // same contract as endAction(): listeners (Live Session) rely on seeing every finished action
    emit onActionEnd(_cur_action);
    _cur_action = nullptr;
    emit currentActionChanged(_undo_index);
  }
}

void ActionManager::undo()
{
  // No history, already at the oldest entry, or a stroke is still open.
  if (_cur_action || _action_stack.empty() || _undo_index >= _action_stack.size())
    return;

  std::size_t const index = _action_stack.size() - _undo_index - 1;
  Action* action = _action_stack[index];
  if (!action)
    return;

  emit aboutToReplayAction(action);
  action->undo();
  emit actionReplayed(action, false);

  _undo_index++;
  emit currentActionChanged(_undo_index);
}

void ActionManager::redo()
{
  if (_cur_action || _action_stack.empty() || !_undo_index)
    return;

  if (_undo_index > _action_stack.size())
    return;

  std::size_t const index = _action_stack.size() - _undo_index;
  if (index >= _action_stack.size())
    return;

  Action* action = _action_stack[index];
  if (!action)
    return;

  emit aboutToReplayAction(action);
  action->undo(true);
  emit actionReplayed(action, true);

  _undo_index--;
  emit currentActionChanged(_undo_index);
}

ActionManager::~ActionManager()
{
  for (auto& action : _action_stack)
  {
    delete action;
  }

  _action_stack.clear();
}
